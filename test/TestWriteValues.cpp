// TestWriteColumns.cpp

#include "CppUTest/TestHarness.h"

extern "C" {
    #include "WriteValues.h"
    #include "CharTypes.h"
}


#define BUFFER_SIZE 21

static char8 WriteBuffer[BUFFER_SIZE];


TEST_GROUP(WriteColumns) {
    void setup() {
        wv_initBuffer(WriteBuffer, BUFFER_SIZE);
    }

    void teardown() {
        wv_resetBuffer();
    }
};



// wc_getCursorPosition


TEST(WriteColumns, getCursorPositionReturnsPosition) {
    wv_setCursorPosition(5);
    BYTES_EQUAL(5, wv_getCursorPosition());
}


TEST(WriteColumns, writeIntegerIncreasesCursorPosition) {
    wv_setCursorPosition(5);
    wv_writeInteger(0, 999, false);
    BYTES_EQUAL(5 + 3, wv_getCursorPosition());
}


// wc_writeInteger


TEST(WriteColumns, writeIntegerWithValue0writes0) {
    wv_writeInteger(0, 999, false);
    STRNCMP_EQUAL("  0", (char*)WriteBuffer, 3);
}


TEST(WriteColumns, writeIntegerToLessSpaceThanNeeded_TruncatesHighSideValue) {
    wv_writeInteger(1234, 999, false);
    STRNCMP_EQUAL("234", (char*)WriteBuffer, 3);
}


TEST(WriteColumns, writeIntegerToMoreSpaceThanNeeded_FillsWithSpaces) {
    wv_writeInteger(1234, 10000, false);
    STRNCMP_EQUAL(" 1234", (char*)WriteBuffer, 5);
}


TEST(WriteColumns, writeIntegerWithLeading0_FillsWith0s) {
    wv_writeInteger(123, 10000, true);
    STRNCMP_EQUAL("00123", (char*)WriteBuffer, 5);
}


TEST(WriteColumns, writeIntegerWithLeading0_FillsWith0andLeavesCursorAtEnd) {
    wv_writeInteger(412, 1234, true);
    STRNCMP_EQUAL("0412", (char*)WriteBuffer, 4);
    BYTES_EQUAL(4, wv_getCursorPosition());
}


// wc_writeHex


TEST(WriteColumns, writeHexWithValue0AndMax15writes0) {
    wv_writeHex(0, 15);
    STRNCMP_EQUAL("0", (char*)WriteBuffer, 1);
}


TEST(WriteColumns, writeHexWithValue0AndMax16writes00) {
    wv_writeHex(0, 16);
    STRNCMP_EQUAL("00", (char*)WriteBuffer, 2);
}


TEST(WriteColumns, writeHexToLessSpaceThanNeeded_TruncatesHighSideValue) {
    wv_writeHex(0x123, 0xFF);
    STRNCMP_EQUAL("23", (char*)WriteBuffer, 2);
}


TEST(WriteColumns, writeHexToMoreSpaceThanNeeded_FillsWithLeadingZeros) {
    wv_writeHex(0xFF, 0x100);
    STRNCMP_EQUAL("0FF", (char*)WriteBuffer, 3);
}


// wc_writeDecimal


TEST(WriteColumns, writeDecimalIncreasesCursorPosition) {
    wv_setCursorPosition(8);
    wv_writeDecimal(0, 9999, 1, false);
    BYTES_EQUAL(8 + 5, wv_getCursorPosition());
}


TEST(WriteColumns, writeDecimalWrites0pt0ifValueIs0) {
    wv_writeDecimal(0, 1111, 1, false);
    STRNCMP_EQUAL("  0.0", (char*)WriteBuffer, 5);
}


TEST(WriteColumns, writeDecimalShiftedBy1_IntroducesPoint) {
    wv_writeDecimal(123, 1111, 1, false);
    STRNCMP_EQUAL(" 12.3\0", (char*)WriteBuffer, 5);
}


TEST(WriteColumns, writeDecimalWithLeading0) {
    wv_writeDecimal(123, 1111, 1, true);
    STRNCMP_EQUAL("012.3\0", (char*)WriteBuffer, 5);
}


TEST(WriteColumns, writeDecimalShiftedBy3_IntroducesZeroAndPoint) {
    wv_writeDecimal(123, 11111, 3, false);
    STRNCMP_EQUAL(" 0.123", (char*)WriteBuffer, 4);

}


TEST(WriteColumns, writeDecimalShiftedBy3_ToLessSpaceThanNeededLeavesOut0) {
    wv_writeDecimal(123, 111, 3, false);
    STRNCMP_EQUAL(".123", (char*)WriteBuffer, 4);

}


TEST(WriteColumns, writeDecimalShiftedBy4_IntroducesZeroPointZero) {
    wv_writeDecimal(123, 11111, 4, false);
    STRNCMP_EQUAL("0.0123\0", (char*)WriteBuffer, 5);

}


// wc_writeChar


TEST(WriteColumns, writeCharIncreasesCursorPositionBy1) {
    wv_setCursorPosition(6);
    wv_writeChar(2, "charSet");
    BYTES_EQUAL(6 + 1, wv_getCursorPosition());
}


TEST(WriteColumns, writeCharWritesASinleCharacterFromACharSet) {
    const char* charSet = "ABCD\0";
    wv_writeChar(2, charSet);
    STRNCMP_EQUAL("C", (char*)WriteBuffer, 1);
}


TEST(WriteColumns, callingWriteCharTwiceWritesTwoConsecutiveCharacters) {
    const char* charSet = "ABCD\0";
    wv_writeChar(3, charSet);
    wv_writeChar(1, charSet);
    STRNCMP_EQUAL("DB", (char*)WriteBuffer, 2);
}


// wc_writeTxt


TEST(WriteColumns, writeTxtIncreasesCursorPosition) {
    wv_setCursorPosition(6);
    wv_writeTxt(STR8("txt"), 5);
    BYTES_EQUAL(6 + 5, wv_getCursorPosition());
}


TEST(WriteColumns, writeTxtWithLessTextThanSpaceFillsWithSpaces) {
    const char8 *txt = STR8("no\0");
    wv_writeTxt(txt, 5);
    STRNCMP_EQUAL("no   \0", (char*)WriteBuffer, 6);
}
