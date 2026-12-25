#include "cseries/cseries.h"
struct a_member { a_member(); ~a_member(); long x; };
struct b_thing { b_thing(); ~b_thing(); a_member one, two; };
b_thing::b_thing() { one.x = 1; }
b_thing::~b_thing() { two.x = 1; }
