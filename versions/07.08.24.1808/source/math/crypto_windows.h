#ifndef __CRYPTO_WINDOWS_H__
#define __CRYPTO_WINDOWS_H__
#pragma once

/* ---------- constants */

enum
{
	k_crypto_hash_size = 32
};

/* ---------- types */

/* A SHA-256 hash. The name is in an assertion; the names of the class and the functions below are ours. */
struct crypto_hash
{
	byte data[k_crypto_hash_size];
};

/* hashes data that comes in several parts */
class c_crypto_hasher
{
public:
	c_crypto_hasher(void);
	~c_crypto_hasher(void);

	bool initialize(void);
	void dispose(void);
	bool add_data(void const *data, unsigned long size);
	bool get_hash(crypto_hash *hash);

private:
	/* HCRYPTPROV and HCRYPTHASH */
	unsigned long m_crypto_provider;
	unsigned long m_hash;
};

/* ---------- prototypes */

bool crypto_hash_data(void const *data, unsigned long size, crypto_hash *hash);
bool crypto_hash_file(wchar_t const *filename, crypto_hash *hash);
bool crypto_hash_file_handle(void *const *file, crypto_hash *hash);
bool crypto_hashes_equal(crypto_hash const *hash0, crypto_hash const *hash1);

#endif // __CRYPTO_WINDOWS_H__
