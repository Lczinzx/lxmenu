#include <algorithm>
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include "../../src/game/backend/ReliablePacketReader.hpp"

void check(bool ok, const char* message)
{
	if (!ok) throw std::runtime_error(message);
	std::cout << "PASS " << message << '\n';
}

struct Fixture
{
	std::array<unsigned char, 1024> bytes{};
	rage::datBitBuffer writer{bytes.data(), static_cast<unsigned>(bytes.size())};

	rage::datBitBuffer Read() const
	{
		rage::datBitBuffer result(const_cast<unsigned char*>(bytes.data()), static_cast<unsigned>(bytes.size()), true);
		result.m_MaxBit = writer.m_BitsRead;
		return result;
	}
};

int main()
{
	using namespace YimMenu;
	Fixture empty;
	check(!ReadReliableDeletions(empty.Read()), "missing reliable header is rejected without reading");
	empty.writer.Write<unsigned>(0, 4);
	check(ReadReliableDeletions(empty.Read())->empty(), "no deletion section preserves normal forwarding");
	Fixture one;
	one.writer.Write<unsigned>(4, 4);
	one.writer.Write<unsigned>(1, 5);
	one.writer.Write<unsigned>(18, 13);
	one.writer.Write<unsigned>(123, 13);
	one.writer.Write<unsigned>(7, 5);
	const auto input = one.Read();
	const auto original = one.bytes;
	const auto records = ReadReliableDeletions(input);
	check(records && records->size() == 1 && (*records)[0].objectId == 123 && (*records)[0].bitOffset == 22,
	    "valid deletion retains object identity and exact frame offset");
	check(one.bytes == original && input.m_BitsRead == 0, "inspection changes neither packet bytes nor caller cursor");
	Fixture combined;
	combined.writer.Write<unsigned>(0, 23); // existing message header
	combined.writer.Write<unsigned>(7, 4);
	combined.writer.Write<unsigned>(1000, 32);
	combined.writer.Write<unsigned>(1, 5);
	combined.writer.Write<unsigned>(8, 13);
	combined.writer.Write<unsigned>(0xA5, 8);
	combined.writer.Write<unsigned>(1, 5);
	combined.writer.Write<unsigned>(16, 13);
	combined.writer.Write<unsigned>(0xCAFE, 16);
	combined.writer.Write<unsigned>(2, 5);
	combined.writer.Write<unsigned>(36, 13);
	const auto offset = combined.writer.m_BitsRead;
	combined.writer.Write<unsigned>(12, 13);
	combined.writer.Write<unsigned>(3, 5);
	combined.writer.Write<unsigned>(4095, 13);
	combined.writer.Write<unsigned>(31, 5);
	auto combinedRead = combined.Read();
	combinedRead.Seek(23);
	auto combinedRecords = ReadReliableDeletions(combinedRead);
	check(combinedRecords && combinedRecords->size() == 2 && (*combinedRecords)[0].bitOffset == offset
	    && (*combinedRecords)[1].bitOffset == offset + 18 && (*combinedRecords)[1].objectId == 4095,
	    "all reliable sections and nonzero frame cursor preserve valid records");
	Fixture malformed;
	malformed.writer.Write<unsigned>(4, 4);
	malformed.writer.Write<unsigned>(1, 5);
	malformed.writer.Write<unsigned>(36, 13); // claims two records, contains one
	malformed.writer.Write<unsigned>(123, 13);
	malformed.writer.Write<unsigned>(7, 5);
	auto legacy = malformed.Read();
	legacy.Read<unsigned>(4);
	legacy.Read<unsigned>(5);
	const auto declaredSize = legacy.Read<unsigned>(13);
	const auto end = legacy.m_BitsRead + declaredSize;
	bool legacyStalls = false;
	for (int iteration = 0; iteration < 4 && legacy.m_BitsRead < end; ++iteration)
	{
		const auto before = legacy.m_BitsRead;
		legacy.Read<unsigned>(13);
		legacy.Read<unsigned>(5);
		if (legacy.m_BitsRead == before) { legacyStalls = true; break; }
	}
	check(legacyStalls, "real bit buffer reproduces nonadvancing legacy loop on truncated frame");
	check(!ReadReliableDeletions(malformed.Read()), "truncated section terminates before processing or rewriting a valid prefix");
	for (unsigned bits = 0; bits < one.writer.m_BitsRead; ++bits)
	{
		auto truncated = one.Read();
		truncated.m_MaxBit = bits;
		if (ReadReliableDeletions(truncated)) throw std::runtime_error("truncation was accepted");
	}
	check(true, "every truncation of the valid packet is rejected");
	Fixture emptySection;
	emptySection.writer.Write<unsigned>(4, 4);
	emptySection.writer.Write<unsigned>(0, 5);
	check(ReadReliableDeletions(emptySection.Read())->empty(), "zero deletion count needs no size or payload");
	Fixture padding;
	padding.writer.Write<unsigned>(4, 4);
	padding.writer.Write<unsigned>(1, 5);
	padding.writer.Write<unsigned>(19, 13);
	padding.writer.Write<unsigned>(77, 13);
	padding.writer.Write<unsigned>(1, 5);
	padding.writer.Write<unsigned>(0, 1);
	check(ReadReliableDeletions(padding.Read())->size() == 1, "partial trailing padding is not decoded as another record");
	Fixture badSkip;
	badSkip.writer.Write<unsigned>(1, 4);
	badSkip.writer.Write<unsigned>(0, 32);
	badSkip.writer.Write<unsigned>(1, 5);
	badSkip.writer.Write<unsigned>(8191, 13);
	check(!ReadReliableDeletions(badSkip.Read()), "oversized earlier reliable section is rejected before seeking");
	auto invalidCursor = one.Read();
	invalidCursor.m_BitsRead = invalidCursor.m_MaxBit + 1;
	check(!ReadReliableDeletions(invalidCursor), "cursor beyond frame cannot underflow remaining size");
	auto nullData = one.Read(); nullData.m_Data = nullptr;
	check(!ReadReliableDeletions(nullData), "null packet data is rejected");
	auto calculator = one.Read(); calculator.m_FlagBits |= 2;
	check(!ReadReliableDeletions(calculator), "size calculator cannot create a nonadvancing read loop");
	check(!ReadReliableDeletions(one.writer), "write buffers cannot be mistaken for received frames");
}
