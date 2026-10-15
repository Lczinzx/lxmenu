#pragma once
struct GPBD_FM
{
	struct Entry { struct { int Rank=7, RP=777, Money=1234; } PlayerStats; } Entries[32];
	static GPBD_FM* Get() { static GPBD_FM data; return &data; }
};
