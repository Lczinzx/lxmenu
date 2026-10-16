#include <algorithm>
#include <array>
#include <cstring>
#include <iostream>
#include <limits>
#include <stdexcept>
#include "../../src/game/backend/ControlPayloadReader.hpp"

namespace
{
	unsigned checks = 0;

	void check(bool ok, const char* message)
	{
		if (!ok) throw std::runtime_error(message);
		++checks;
		std::cout << "PASS " << message << '\n';
	}

	struct Fixture
	{
		std::array<unsigned char, 4096> bytes{};
		rage::datBitBuffer writer{bytes.data(), static_cast<unsigned>(bytes.size())};
		unsigned bitOffset;
		unsigned cursor;

		explicit Fixture(unsigned offset = 0, unsigned initialCursor = 0) : bitOffset(offset), cursor(initialCursor)
		{
			writer.m_BitOffset = bitOffset;
			writer.Seek(static_cast<int>(cursor));
		}

		void Header(unsigned length, bool fromClient = false, unsigned padding = 0)
		{
			writer.Write<unsigned>(length, 11);
			writer.Write<bool>(fromClient, 1);
			writer.Write<unsigned>(padding, 4);
		}

		static unsigned Byte(unsigned index) { return (index * 73 + 0x35) & 0xFF; }

		void Body(unsigned length)
		{
			for (unsigned index = 0; index < length; ++index)
				writer.Write<unsigned>(Byte(index), 8);
		}

		rage::datBitBuffer Read() const
		{
			rage::datBitBuffer result(const_cast<unsigned char*>(bytes.data()), static_cast<unsigned>(bytes.size()), true);
			result.m_MaxBit = writer.m_BitsRead;
			result.m_BitOffset = bitOffset;
			result.m_BitsRead = cursor;
			return result;
		}
	};

	bool ExactBody(const YimMenu::ControlPayload& payload, unsigned length)
	{
		if (payload.length != length || payload.fromClient) return false;
		for (unsigned index = 0; index < length; ++index)
			if (static_cast<unsigned char>(payload.data[index]) != Fixture::Byte(index)) return false;
		return true;
	}
}

int main()
{
	using namespace YimMenu;
	Fixture empty;
	check(!ReadControlPayload(empty.Read()), "empty frame is rejected before header reads");

	Fixture one;
	one.Header(1);
	one.Body(1);
	const auto input = one.Read();
	const auto inputBefore = input;
	const auto bytesBefore = one.bytes;
	const auto parsed = ReadControlPayload(input);
	check(parsed && ExactBody(*parsed, 1), "one generic payload byte is preserved exactly");
	check(parsed && std::all_of(parsed->data.begin() + 1, parsed->data.end(), [](char byte) { return byte == 0; }),
	    "unused destination bytes remain initialized");
	check(one.bytes == bytesBefore && input.m_Data == inputBefore.m_Data && input.m_BitsRead == inputBefore.m_BitsRead
	        && input.m_BitOffset == inputBefore.m_BitOffset && input.m_MaxBit == inputBefore.m_MaxBit
	        && input.m_CurBit == inputBefore.m_CurBit && input.m_HighestBitsRead == inputBefore.m_HighestBitsRead
	        && input.m_FlagBits == inputBefore.m_FlagBits,
	    "inspection changes neither frame bytes nor caller buffer state");

	for (unsigned bits = 0; bits < one.writer.m_BitsRead; ++bits)
	{
		auto truncated = one.Read();
		truncated.m_MaxBit = bits;
		if (ReadControlPayload(truncated)) throw std::runtime_error("truncated header or one-byte body was accepted");
	}
	check(true, "every bit truncation of header padding and one-byte body is rejected");

	Fixture maximum;
	maximum.Header(1028);
	maximum.Body(1028);
	const auto maximumPayload = ReadControlPayload(maximum.Read());
	check(maximumPayload && ExactBody(*maximumPayload, 1028), "maximum 1028-byte body fits and preserves every byte");
	auto lastBitMissing = maximum.Read();
	--lastBitMissing.m_MaxBit;
	check(!ReadControlPayload(lastBitMissing), "maximum body missing its final bit is rejected");

	Fixture tooLarge;
	tooLarge.Header(1029);
	tooLarge.Body(1029);
	check(!ReadControlPayload(tooLarge.Read()), "1029-byte declaration is rejected despite complete physical body");
	Fixture fieldMaximum;
	fieldMaximum.Header(2047);
	fieldMaximum.Body(2047);
	check(!ReadControlPayload(fieldMaximum.Read()), "maximum 11-bit declaration cannot overrun destination");
	Fixture zero;
	zero.Header(0);
	const auto zeroPayload = ReadControlPayload(zero.Read());
	check(zeroPayload && !zeroPayload->fromClient && zeroPayload->length == 0
	        && std::all_of(zeroPayload->data.begin(), zeroPayload->data.end(), [](char byte) { return byte == 0; }),
	    "zero-byte body preserves the previous zero-filled result without copying");

	Fixture padded;
	padded.Header(3, false, 15);
	padded.Body(3);
	const auto paddedPayload = ReadControlPayload(padded.Read());
	check(paddedPayload && ExactBody(*paddedPayload, 3), "nonzero padding is skipped relatively without interpreting its value");

	Fixture prefixed(0, 23);
	prefixed.Header(7, false, 10);
	prefixed.Body(7);
	const auto prefixedRead = prefixed.Read();
	const auto prefixedPayload = ReadControlPayload(prefixedRead);
	check(prefixedPayload && ExactBody(*prefixedPayload, 7) && prefixedRead.m_BitsRead == 23,
	    "nonzero caller cursor keeps the exact relative header and body positions");

	Fixture offset(13, 23);
	offset.Header(9, false, 5);
	offset.Body(9);
	const auto offsetPayload = ReadControlPayload(offset.Read());
	check(offsetPayload && ExactBody(*offsetPayload, 9), "valid nonbyte bit offset and initial cursor preserve body bytes");

	Fixture client;
	client.Header(2047, true, 11); // No body: this direction is delegated intact.
	const auto clientRead = client.Read();
	const auto clientPayload = ReadControlPayload(clientRead);
	check(clientPayload && clientPayload->fromClient && clientPayload->length == 2047
	        && std::all_of(clientPayload->data.begin(), clientPayload->data.end(), [](char byte) { return byte == 0; })
	        && clientRead.m_BitsRead == 0,
	    "client direction exposes metadata without copying or requiring its delegated body");
	Fixture zeroClient;
	zeroClient.Header(0, true);
	const auto zeroClientPayload = ReadControlPayload(zeroClient.Read());
	check(zeroClientPayload && zeroClientPayload->fromClient && zeroClientPayload->length == 0,
	    "delegated client direction does not impose server body policy");
	auto clientMissingPadding = client.Read();
	clientMissingPadding.m_MaxBit = 15;
	check(!ReadControlPayload(clientMissingPadding), "client direction still requires the full fixed header and padding");

	auto nullData = one.Read();
	nullData.m_Data = nullptr;
	check(!ReadControlPayload(nullData), "null packet data is rejected");
	check(!ReadControlPayload(one.writer), "write buffer cannot be parsed as a received frame");
	auto calculator = one.Read();
	calculator.m_FlagBits |= 2;
	check(!ReadControlPayload(calculator), "size calculator is rejected before any read");
	auto cursorPastEnd = one.Read();
	cursorPastEnd.m_BitsRead = cursorPastEnd.m_MaxBit + 1;
	check(!ReadControlPayload(cursorPastEnd), "cursor beyond end cannot underflow remaining bits");

	auto wrappedCursor = one.Read();
	wrappedCursor.m_BitsRead = std::numeric_limits<unsigned>::max() - 7;
	wrappedCursor.m_MaxBit = std::numeric_limits<unsigned>::max();
	check(!ReadControlPayload(wrappedCursor), "near-wrapping cursor is rejected before header arithmetic");
	auto wrappedOffset = one.Read();
	wrappedOffset.m_BitOffset = std::numeric_limits<unsigned>::max() - 7;
	check(!ReadControlPayload(wrappedOffset), "near-wrapping bit offset is rejected before real reader access");
	auto signedHeaderEnd = one.Read();
	signedHeaderEnd.m_BitOffset = static_cast<unsigned>(std::numeric_limits<int>::max()) - 8;
	check(!ReadControlPayload(signedHeaderEnd), "fixed header cannot cross the real reader signed offset limit");
	auto combinedOverflow = one.Read();
	combinedOverflow.m_BitOffset = static_cast<unsigned>(std::numeric_limits<int>::max()) - 4;
	combinedOverflow.m_BitsRead = 8;
	combinedOverflow.m_MaxBit = 32;
	check(!ReadControlPayload(combinedOverflow), "combined cursor and bit offset are checked without overflow");
	auto bodyCrossesSignedEnd = one.Read();
	bodyCrossesSignedEnd.m_BitsRead = 16;
	bodyCrossesSignedEnd.m_BitOffset = static_cast<unsigned>(std::numeric_limits<int>::max()) - 20;
	check(!HasControlPayloadBits(bodyCrossesSignedEnd, 8),
	    "body range cannot cross the signed offset limit after a valid header range");
	auto signedCursor = one.Read();
	signedCursor.m_BitsRead = static_cast<unsigned>(std::numeric_limits<int>::max()) + 1;
	signedCursor.m_MaxBit = std::numeric_limits<unsigned>::max();
	check(!ReadControlPayload(signedCursor), "cursor beyond signed reader range is rejected despite available declared bits");
	check(!HasControlPayloadBits(one.Read(), std::numeric_limits<unsigned>::max()),
	    "oversized requested range is rejected without addition wrap");

	std::cout << "PASS_COUNT " << checks << '\n';
}
