/* ---------- headers */

#define WINVER 0x0500
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0500

#include <atlbase.h>
#include <atlcom.h>
#include <atlstr.h>
#include <strmif.h>
#include <amvideo.h>
#include <control.h>
#include <uuids.h>
#include <vfwmsgs.h>

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "cseries/progress.h"
#include "libtiff/tiffio.h"
#include "text/unicode.h"
#include "tool/import_video_windows.h"

#include <stdlib.h>

/* ---------- constants */

#define THIS_FILE ".\\import_video_windows.cpp"

enum
{
	DEFAULT_FRAME_RATE = 30,
	SCREEN_WIDTH = 640,
	SCREEN_HEIGHT = 480,
	MINIMUM_SCREEN_SIZE_MULTIPLE = -5,
	MAXIMUM_SCREEN_SIZE_MULTIPLE = 32,
	MAXIMUM_VIDEO_PATH_LENGTH = 261
};

/* ---------- classes */

/* A DirectShow filter with one output pin (both are this object) that sends the pictures frame000000.tif, frame000001.tif ... of a directory. */
class c_tiff_capture_filter :
	public IPin,
	public IBaseFilter,
	public CComObjectRootEx<CComMultiThreadModel>
{
public:
	BEGIN_COM_MAP(c_tiff_capture_filter)
		COM_INTERFACE_ENTRY(IPin)
		COM_INTERFACE_ENTRY(IBaseFilter)
		COM_INTERFACE_ENTRY(IMediaFilter)
	END_COM_MAP()

	c_tiff_capture_filter(void) :
		m_filter_graph(NULL)
	{
	}

	void initialize(char const *source_directory, long frame_rate, long movie_width, long movie_height, long frame_count);
	void add_frames(void);

	/* IPin */
	STDMETHOD(Connect)(IPin *receive_pin, AM_MEDIA_TYPE const *media_type);
	STDMETHOD(ReceiveConnection)(IPin *connector, AM_MEDIA_TYPE const *media_type) { return E_NOTIMPL; }
	STDMETHOD(Disconnect)(void);
	STDMETHOD(ConnectedTo)(IPin **pin);
	STDMETHOD(ConnectionMediaType)(AM_MEDIA_TYPE *media_type) { return E_NOTIMPL; }
	STDMETHOD(QueryPinInfo)(PIN_INFO *info);
	STDMETHOD(QueryDirection)(PIN_DIRECTION *direction);
	STDMETHOD(QueryId)(LPWSTR *id) { return E_NOTIMPL; }
	STDMETHOD(QueryAccept)(AM_MEDIA_TYPE const *media_type) { return E_NOTIMPL; }
	STDMETHOD(EnumMediaTypes)(IEnumMediaTypes **enumerator) { return E_NOTIMPL; }
	STDMETHOD(QueryInternalConnections)(IPin **pins, ULONG *pin_count) { return E_NOTIMPL; }
	STDMETHOD(EndOfStream)(void) { return E_NOTIMPL; }
	STDMETHOD(BeginFlush)(void) { return E_NOTIMPL; }
	STDMETHOD(EndFlush)(void) { return E_NOTIMPL; }
	STDMETHOD(NewSegment)(REFERENCE_TIME start, REFERENCE_TIME stop, double rate) { return E_NOTIMPL; }

	/* IBaseFilter */
	STDMETHOD(GetClassID)(CLSID *class_id) { return E_NOTIMPL; }
	STDMETHOD(Stop)(void);
	STDMETHOD(Pause)(void);
	STDMETHOD(Run)(REFERENCE_TIME start);
	STDMETHOD(GetState)(DWORD milliseconds, FILTER_STATE *state);
	STDMETHOD(SetSyncSource)(IReferenceClock *clock);
	STDMETHOD(GetSyncSource)(IReferenceClock **clock);
	STDMETHOD(EnumPins)(IEnumPins **enumerator);
	STDMETHOD(FindPin)(LPCWSTR id, IPin **pin) { return E_NOTIMPL; }
	STDMETHOD(QueryFilterInfo)(FILTER_INFO *info);
	STDMETHOD(JoinFilterGraph)(IFilterGraph *graph, LPCWSTR name);
	STDMETHOD(QueryVendorInfo)(LPWSTR *vendor_info);

private:
	long m_frame_rate;
	long m_movie_width;
	long m_movie_height;
	long m_frame_count;
	CStringA m_source_directory;
	REFERENCE_TIME m_start_time;
	FILTER_STATE m_state;
	IFilterGraph *m_filter_graph;
	CComPtr<IPin> m_connected_pin;
	CComPtr<IMemInputPin> m_input_pin;
	CComPtr<IMemAllocator> m_allocator;
	CComPtr<IReferenceClock> m_clock;
	AM_MEDIA_TYPE m_media_type;
	AM_MEDIA_TYPE *m_media_type_pointer;
	VIDEOINFO m_video_info;
};

/* ---------- code */

static inline long scale_screen_dimension(long dimension, long multiple)
{
	multiple = PIN(multiple, MINIMUM_SCREEN_SIZE_MULTIPLE, MAXIMUM_SCREEN_SIZE_MULTIPLE);

	return multiple > 0 ? dimension * multiple : dimension / (1 << -multiple);
}

void c_tiff_capture_filter::add_frames(void)
{
	if (m_allocator)
	{
		progress_new("adding video frames");

		for (long frame_index = 0; frame_index < m_frame_count; frame_index++)
		{
			CComPtr<IMediaSample> sample;

			if (SUCCEEDED(m_allocator->GetBuffer(&sample, NULL, NULL, 0)))
			{
				unsigned long *output;
				long output_length;
				char file_name[MAXIMUM_VIDEO_PATH_LENGTH];
				TIFF *tiff;

				sample->GetPointer((BYTE **)&output);
				output_length = sample->GetSize();
				match_assert(THIS_FILE, 389, output_length>=m_movie_width*m_movie_height*4);

				csnzprintf(file_name, sizeof(file_name), "%s\\frame%06d.tif", (char const *)m_source_directory, frame_index);
				tiff = TIFFOpen(file_name, "r");

				if (tiff)
				{
					long width;
					long height;

					if (TIFFGetField(tiff, TIFFTAG_IMAGEWIDTH, &width) &&
						TIFFGetField(tiff, TIFFTAG_IMAGELENGTH, &height) &&
						m_movie_width == width &&
						m_movie_height == height)
					{
						if (TIFFSetField(tiff, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT) &&
							TIFFReadRGBAImage(tiff, width, height, output, 0))
						{
							REFERENCE_TIME start_time;
							REFERENCE_TIME end_time;
							HRESULT result;

							// libtiff has red in the lowest byte, the video blue
							for (long pixel_index = 0; pixel_index < width * height; pixel_index++)
							{
								unsigned long pixel = output[pixel_index];

								output[pixel_index] = 0xff000000 | (TIFFGetR(pixel) << 16) | (TIFFGetG(pixel) << 8) | TIFFGetB(pixel);
							}

							start_time = (REFERENCE_TIME)(frame_index * 0.0000001f / m_frame_rate);
							end_time = (REFERENCE_TIME)((frame_index + 1) * 0.0000001f / m_frame_rate);
							sample->SetTime(&start_time, &end_time);
							sample->SetSyncPoint(TRUE);
							sample->SetActualDataLength(m_movie_width * m_movie_height * 4);
							result = m_input_pin->Receive(sample);

							if (FAILED(result))
							{
								error(_error_silent, "could not add frame '%s' to video stream: (hr= 0x%08x)", file_name, result);
							}
						}
						else
						{
							error(_error_silent, "could not read in '%s'", file_name);
						}
					}
					else
					{
						error(_error_silent, "'%s' is not of the right size (%dx%d)", file_name, m_movie_width, m_movie_height);
					}

					TIFFClose(tiff);
				}
				else
				{
					error(_error_silent, "'%s' does not exist or is not a valid TIFF file", file_name);
				}
			}

			progress_update(frame_index + 1, m_frame_count);
		}

		progress_done();
	}
}

STDMETHODIMP c_tiff_capture_filter::QueryPinInfo(PIN_INFO *info)
{
	HRESULT result = E_POINTER;

	if (info)
	{
		info->pFilter = this;
		info->pFilter->AddRef();
		info->dir = PINDIR_OUTPUT;
		ustrnzcpy(info->achName, L"~Capture", NUMBEROF(info->achName));
		result = S_OK;
	}

	return result;
}

STDMETHODIMP c_tiff_capture_filter::QueryDirection(PIN_DIRECTION *direction)
{
	HRESULT result = E_POINTER;

	if (direction)
	{
		*direction = PINDIR_OUTPUT;
		result = S_OK;
	}

	return result;
}

STDMETHODIMP c_tiff_capture_filter::Stop(void)
{
	m_state = State_Stopped;

	return S_OK;
}

STDMETHODIMP c_tiff_capture_filter::Pause(void)
{
	m_state = State_Paused;

	return S_OK;
}

STDMETHODIMP c_tiff_capture_filter::Run(REFERENCE_TIME start)
{
	m_start_time = start;
	m_state = State_Running;

	return S_OK;
}

STDMETHODIMP c_tiff_capture_filter::GetState(DWORD milliseconds, FILTER_STATE *state)
{
	HRESULT result = E_POINTER;

	if (state)
	{
		*state = m_state;
		result = S_OK;
	}

	return result;
}

STDMETHODIMP c_tiff_capture_filter::EnumPins(IEnumPins **enumerator)
{
	*enumerator = NULL;

	return S_OK;
}

STDMETHODIMP c_tiff_capture_filter::QueryFilterInfo(FILTER_INFO *info)
{
	HRESULT result = E_POINTER;

	if (info)
	{
		usnzprintf(info->achName, NUMBEROF(info->achName), L"tiff capture filter");
		info->pGraph = m_filter_graph;
		info->pGraph->AddRef();
		result = S_OK;
	}

	return result;
}

STDMETHODIMP c_tiff_capture_filter::JoinFilterGraph(IFilterGraph *graph, LPCWSTR name)
{
	m_filter_graph = graph;

	return S_OK;
}

STDMETHODIMP c_tiff_capture_filter::QueryVendorInfo(LPWSTR *vendor_info)
{
	wchar_t const vendor[] = L"bungie capture!";
	HRESULT result = E_POINTER;

	if (vendor_info)
	{
		*vendor_info = (LPWSTR)CoTaskMemAlloc(sizeof(vendor));
		ustrnzcpy(*vendor_info, vendor, NUMBEROF(vendor));
		result = S_OK;
	}

	return result;
}

STDMETHODIMP c_tiff_capture_filter::Disconnect(void)
{
	if (m_allocator)
	{
		m_allocator->Decommit();
	}

	m_connected_pin = NULL;
	m_input_pin = NULL;
	m_allocator = NULL;
	m_clock = NULL;

	return S_OK;
}

STDMETHODIMP c_tiff_capture_filter::ConnectedTo(IPin **pin)
{
	HRESULT result = E_POINTER;

	if (pin)
	{
		if (m_connected_pin)
		{
			*pin = m_connected_pin;
			(*pin)->AddRef();
			result = S_OK;
		}
		else
		{
			result = VFW_E_NOT_CONNECTED;
		}
	}

	return result;
}

STDMETHODIMP c_tiff_capture_filter::SetSyncSource(IReferenceClock *clock)
{
	m_clock = clock;

	return S_OK;
}

STDMETHODIMP c_tiff_capture_filter::GetSyncSource(IReferenceClock **clock)
{
	HRESULT result = E_POINTER;

	if (clock)
	{
		*clock = m_clock;

		if (*clock)
		{
			(*clock)->AddRef();
		}
		result = S_OK;
	}

	return result;
}

STDMETHODIMP c_tiff_capture_filter::Connect(IPin *receive_pin, AM_MEDIA_TYPE const *media_type)
{
	if (receive_pin)
	{
		CComPtr<IMemInputPin> input_pin;

		receive_pin->QueryInterface(__uuidof(IMemInputPin), (void **)&input_pin);

		if (input_pin && SUCCEEDED(receive_pin->ReceiveConnection(this, &m_media_type)))
		{
			CComPtr<IMemAllocator> allocator;

			if (SUCCEEDED(input_pin->GetAllocator(&allocator)))
			{
				ALLOCATOR_PROPERTIES properties;
				ALLOCATOR_PROPERTIES actual_properties;

				properties.cBuffers = 1;
				properties.cbBuffer = m_movie_width * m_movie_height * 4;
				properties.cbAlign = 4;
				properties.cbPrefix = 0;
				allocator->Decommit();
				allocator->SetProperties(&properties, &actual_properties);
				input_pin->NotifyAllocator(allocator, FALSE);

				if (SUCCEEDED(allocator->Commit()))
				{
					m_allocator = allocator;
					m_connected_pin = receive_pin;
					m_input_pin = input_pin;
				}
			}
		}
	}

	return S_OK;
}

void c_tiff_capture_filter::initialize(char const *source_directory, long frame_rate, long movie_width, long movie_height, long frame_count)
{
	m_source_directory = source_directory;
	m_frame_rate = frame_rate;
	m_movie_width = movie_width;
	m_movie_height = movie_height;
	m_frame_count = frame_count;

	m_media_type_pointer = &m_media_type;
	csmemset(&m_media_type, 0, sizeof(m_media_type));
	m_media_type.majortype = MEDIATYPE_Video;
	m_media_type.subtype = MEDIASUBTYPE_ARGB32;
	m_media_type.bFixedSizeSamples = TRUE;
	m_media_type.bTemporalCompression = FALSE;
	m_media_type.formattype = FORMAT_VideoInfo;
	m_media_type.cbFormat = sizeof(m_video_info);
	m_media_type.pbFormat = (BYTE *)&m_video_info;

	csmemset(&m_video_info, 0, sizeof(m_video_info));
	m_video_info.bmiHeader.biSize = sizeof(m_video_info.bmiHeader);
	m_video_info.bmiHeader.biWidth = movie_width;
	m_video_info.bmiHeader.biHeight = movie_height;
	m_video_info.bmiHeader.biPlanes = 1;
	m_video_info.bmiHeader.biBitCount = 32;
	m_video_info.bmiHeader.biCompression = BI_RGB;
	m_video_info.bmiHeader.biSizeImage = DIBSIZE(m_video_info.bmiHeader);
	m_video_info.AvgTimePerFrame = (REFERENCE_TIME)(10000000.0 / frame_rate);
	m_media_type.lSampleSize = m_video_info.bmiHeader.biSizeImage;
}

void video_from_bitmaps(char **arguments)
{
	CComModule module;

	CoInitialize(NULL);

	{
		long frame_rate = atoi(arguments[2]);
		long frame_count;
		long screen_size_multiple;
		long movie_width;
		long movie_height;

		if (frame_rate <= 0)
		{
			frame_rate = DEFAULT_FRAME_RATE;
		}

		frame_count = frame_rate * atoi(arguments[3]);
		screen_size_multiple = atoi(arguments[4]);
		movie_width = scale_screen_dimension(SCREEN_WIDTH, screen_size_multiple);
		movie_height = scale_screen_dimension(SCREEN_HEIGHT, screen_size_multiple);

		CComObjectStackEx<c_tiff_capture_filter> filter;
		CComPtr<IGraphBuilder> graph;
		CComPtr<ICaptureGraphBuilder2> capture_graph;

		CoCreateInstance(CLSID_FilterGraph, NULL, CLSCTX_INPROC_SERVER, __uuidof(IGraphBuilder), (void **)&graph);
		CoCreateInstance(CLSID_CaptureGraphBuilder2, NULL, CLSCTX_INPROC_SERVER, __uuidof(ICaptureGraphBuilder2), (void **)&capture_graph);

		if (graph && capture_graph)
		{
			filter.initialize(arguments[1], frame_rate, movie_width, movie_height, frame_count);
			capture_graph->SetFiltergraph(graph);

			CComQIPtr<IMediaControl> media_control(graph);

			if (media_control)
			{
				CComPtr<IBaseFilter> multiplexer;
				wchar_t file_name[MAXIMUM_VIDEO_PATH_LENGTH];

				usnzprintf(file_name, NUMBEROF(file_name), L"%S.avi", arguments[0]);

				if (SUCCEEDED(capture_graph->SetOutputFileName(&MEDIASUBTYPE_Avi, file_name, &multiplexer, NULL)) &&
					SUCCEEDED(graph->AddFilter(&filter, L"Source")))
				{
					CComPtr<IPin> input_pin;

					multiplexer->FindPin(L"Input 01", &input_pin);

					if (SUCCEEDED(graph->Connect(&filter, input_pin)))
					{
						media_control->Run();
						filter.add_frames();
						media_control->Stop();
					}
				}
			}
		}
	}

	CoUninitialize();
}
