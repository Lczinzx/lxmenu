#include <algorithm>
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include "../../src/game/backend/PackedEventReader.hpp"

void check(bool ok, const char* message)
{
	if (!ok) throw std::runtime_error(message);
	std::cout << "PASS " << message << '\n';
}

struct Fixture
{
	std::array<unsigned char, 4096> bytes{};
	rage::datBitBuffer writer{bytes.data(), static_cast<unsigned>(bytes.size())};

	rage::datBitBuffer Read() const
	{
		rage::datBitBuffer result(const_cast<unsigned char*>(bytes.data()), static_cast<unsigned>(bytes.size()), true);
		result.m_MaxBit = writer.m_BitsRead;
		return result;
	}

	void Header(unsigned count, unsigned bits)
	{
		writer.Write<unsigned>(count, 5);
		writer.Write<unsigned>(bits, 15);
	}

	void Payload(unsigned bits, unsigned seed)
	{
		for (unsigned index = 0; index < bits / 8; ++index) writer.Write<unsigned>((seed + index) & 255, 8);
		if (const auto tail = bits % 8) writer.Write<unsigned>(seed & ((1u << tail) - 1), tail);
	}

	void Event(unsigned id, unsigned index, unsigned handled, unsigned payloadBits, bool extra = false, unsigned seed = 0xAB)
	{
		writer.Write<unsigned>(id, 7);
		writer.Write<unsigned>(index, 9);
		writer.Write<unsigned>(handled, 8);
		writer.Write<unsigned>(payloadBits, 15);
		writer.Write<bool>(extra, 1);
		if (extra) writer.Write<unsigned>(0xCAFE, 16);
		Payload(payloadBits, seed);
	}
};

int main()
{
	using namespace YimMenu;
	Fixture empty;
	check(!ReadPackedEvents(empty.Read()), "missing packed-event header is rejected");
	empty.Header(0, 0);
	check(ReadPackedEvents(empty.Read())->empty(), "empty packed-event section preserves normal forwarding");
	Fixture one;
	one.Header(1, 51);
	one.Event(77, 511, 0xA5, 11, false, 0xAD);
	const auto input = one.Read();
	const auto original = one.bytes;
	const auto records = ReadPackedEvents(input);
	check(records && records->size() == 1 && records->front().eventId == 77
		&& records->front().eventIndex == 511 && records->front().handledBits == 0xA5 && records->front().payloadBits == 11,
		"valid packed event retains event identity, index, acknowledgement and payload length");
	check(records->front().payload == std::vector<std::uint8_t>({0xAD, 0xA0, 0}),
		"non-byte payload retains bits with zeroed trailing bits and guard byte");
	check(one.bytes == original && input.m_BitsRead == 0 && input.m_MaxBit == one.writer.m_BitsRead,
		"packed-event inspection changes neither frame bytes nor caller cursor and limit");
	Fixture combined;
	combined.writer.Write<unsigned>(0x123456, 23);
	combined.Header(2, 112);
	combined.Event(12, 3, 4, 16, true, 0xB1);
	combined.Event(78, 7, 8, 0);
	auto combinedInput = combined.Read();
	combinedInput.Seek(23);
	const auto combinedRecords = ReadPackedEvents(combinedInput);
	check(combinedRecords && combinedRecords->size() == 2 && combinedRecords->front().payload[0] == 0xB1
		&& combinedRecords->front().payload[1] == 0xB2 && combinedRecords->back().eventId == 78
		&& combinedRecords->back().payloadBits == 0 && combinedRecords->back().payload == std::vector<std::uint8_t>({0}),
		"multiple events, optional field, zero payload and nonzero frame cursor remain aligned");
	for (unsigned bits = 0; bits < one.writer.m_BitsRead; ++bits)
	{
		auto truncated = one.Read(); truncated.m_MaxBit = bits;
		if (ReadPackedEvents(truncated)) throw std::runtime_error("accepted truncated packed event");
	}
	check(true, "every physical truncation of a valid packed event is rejected before dispatch");
	for (unsigned bits = 23; bits < combined.writer.m_BitsRead; ++bits)
	{
		auto truncated = combinedInput; truncated.m_MaxBit = bits;
		if (ReadPackedEvents(truncated)) throw std::runtime_error("accepted truncated second packed event");
	}
	check(true, "truncated later event never yields a partially decoded prefix");
	Fixture malformed;
	malformed.Header(1, 80);
	auto legacy = malformed.Read();
	legacy.Read<unsigned>(5);
	unsigned remaining = legacy.Read<unsigned>(15);
	const auto before = legacy.m_BitsRead;
	legacy.Read<unsigned>(7); legacy.Read<unsigned>(9); legacy.Read<unsigned>(8); legacy.Read<unsigned>(15); legacy.Read<bool>(1);
	remaining -= legacy.m_BitsRead - before;
	check(remaining == 80 && legacy.m_BitsRead == before,
		"real bit buffer reproduces nonadvancing legacy packed-event loop on a truncated frame");
	check(!ReadPackedEvents(malformed.Read()), "declared section beyond physical frame is rejected without a read loop");
	Fixture shortHeader;
	shortHeader.Header(1, 39);
	shortHeader.Payload(39, 0);
	check(!ReadPackedEvents(shortHeader.Read()), "39 header bits cannot omit the required optional-field flag");
	Fixture optional;
	optional.Header(1, 40);
	optional.writer.Write<unsigned>(0, 7); optional.writer.Write<unsigned>(0, 9); optional.writer.Write<unsigned>(0, 8);
	optional.writer.Write<unsigned>(0, 15); optional.writer.Write<bool>(true, 1);
	check(!ReadPackedEvents(optional.Read()), "optional field must fit completely within the declared section");
	Fixture crossing;
	crossing.Header(1, 40);
	crossing.Event(1, 2, 3, 16);
	check(!ReadPackedEvents(crossing.Read()), "event payload cannot consume physical data outside the declared section");
	Fixture oversized;
	oversized.Header(0, 7297); oversized.Payload(7297, 0);
	check(!ReadPackedEvents(oversized.Read()), "oversized packed sections return to original receiver instead of partial decoding");
	Fixture maximum;
	maximum.Header(1, 7296); maximum.Event(1, 2, 3, 7256);
	const auto maximumRecords = ReadPackedEvents(maximum.Read());
	check(maximumRecords && maximumRecords->size() == 1 && maximumRecords->front().payloadBits == 7256
		&& maximumRecords->front().payload.size() == 908,
		"largest supported packed section decodes within its exact payload bounds");
	for (unsigned padding = 1; padding < 39; ++padding)
	{
		Fixture padded;
		padded.Header(1, 40 + padding); padded.Event(1, 2, 3, 0); padded.Payload(padding, 0);
		const auto result = ReadPackedEvents(padded.Read());
		if (!result || result->size() != 1) throw std::runtime_error("changed base padding interpretation");
	}
	check(true, "base menu interpretation of trailing padding is preserved");
	Fixture countHint;
	countHint.Header(0, 40); countHint.Event(1, 2, 3, 0);
	check(ReadPackedEvents(countHint.Read())->size() == 1,
		"section decoding retains the base menu behavior for the count hint");
	for (unsigned bits = 0; bits <= 80; ++bits)
	{
		Fixture varying;
		varying.Header(1, 40 + bits); varying.Event(1, 2, 3, bits, false, 0xAD);
		const auto result = ReadPackedEvents(varying.Read());
		if (!result || result->size() != 1) throw std::runtime_error("valid payload length rejected");
		const auto& payload = result->front().payload;
		for (unsigned index = 0; index < bits / 8; ++index)
			if (payload[index] != ((0xAD + index) & 255)) throw std::runtime_error("changed payload byte");
		if (const auto tail = bits % 8)
			if (payload[bits / 8] != ((0xAD & ((1u << tail) - 1)) << (8 - tail))) throw std::runtime_error("changed payload tail");
	}
	check(true, "all payload lengths from zero through 80 bits preserve byte and tail content");
	Fixture shifted;
	shifted.writer.Write<unsigned>(0x5A, 8);
	shifted.Header(1, 51); shifted.Event(77, 511, 0xA5, 11, false, 0xAD);
	auto shiftedInput = shifted.Read(); shiftedInput.m_BitOffset = 8; shiftedInput.m_MaxBit -= 8;
	const auto shiftedRecords = ReadPackedEvents(shiftedInput);
	check(shiftedRecords && shiftedRecords->front().payload == records->front().payload,
		"nonzero bit-buffer data offset preserves payload content");
	auto cursor = one.Read(); cursor.m_BitsRead = cursor.m_MaxBit + 1;
	check(!ReadPackedEvents(cursor), "cursor beyond physical frame cannot underflow the available size");
	auto nullData = one.Read(); nullData.m_Data = nullptr;
	check(!ReadPackedEvents(nullData), "null packed-event data is rejected");
	auto calculator = one.Read(); calculator.m_FlagBits |= 2;
	check(!ReadPackedEvents(calculator), "size calculator cannot produce a nonadvancing packed-event loop");
	check(!ReadPackedEvents(one.writer), "write buffers cannot be parsed as received packed events");
	auto overflowing = one.Read(); overflowing.m_BitOffset = UINT32_MAX;
	check(!ReadPackedEvents(overflowing), "data-offset arithmetic overflow is rejected before reading fields");
}
