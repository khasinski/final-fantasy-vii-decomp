// Every object of the streaming part has its own copy of these pointers, also the ones that do not use them.
static volatile u_char* cd_index = (u_char*)0x1F801800;
static volatile u_char* cd_response = (u_char*)0x1F801801;
static volatile u_char* cd_data = (u_char*)0x1F801802;
static volatile u_char* cd_request = (u_char*)0x1F801803;
