// TestRecordWriter.cpp

#include "CppUTest/UtestMacros.h"
#include "cpputestUtils.h"

extern "C" {
    #include "EeHw.h"
    #include "BitsOfData.h"
    #include "SchemaForTesting.h"
    #include "RecordWriter.h"
}

#define BUFFER_SIZE 21

static char8 WriteBuffer[BUFFER_SIZE];
static BDB_recordFieldPropertiesT *fieldProps = NULL;

static uint8_t length(const char8 *txt) {
    for (uint8_t length = 0; ; length++) {
        if (txt[length] == '\0') return length;
    }
}


static const char8 *texts[] = {
  STR8("yes"),
  STR8("zero"),
  STR8("no"),
  STR8(" {&0} {&1}{&2}{&3}{&4}-{&7}"),
  STR8(" {^7}")
};


static uint8_t getTxt(const char8 **txtPtr,
                      const uint8_t txtId) {
    if (txtPtr != NULL) { // in case of length-only call
        *txtPtr = texts[txtId];
    }
    return length(texts[txtId]);
}


TEST_GROUP(getRecordFieldProperties) {
    void setup() {
        eeClear();
        BDB_openDataBase(&dbaseDef, WriteBuffer, BUFFER_SIZE, getTxt);
    }

    void teardown() {
        BDB_closeDataBase();
    }

    bool FIELDPROPS_EQUAL(uint8_t columnId,
                          uint8_t cursorPos,
                          uint16_t editStep,
                          uint8_t fpId) {
        BYTES_EQUAL_TEXT(columnId,
                         fieldProps->fields[fpId].columnId,
                         StringFromFormat("columnId @ fieldProp[%d]",
                                          fpId).asCharString());
        BYTES_EQUAL_TEXT(cursorPos,
                         fieldProps->fields[fpId].cursorPos,
                         StringFromFormat("cursorPos @ fieldProp[%d]",
                                          fpId).asCharString());
        LONGS_EQUAL_TEXT(editStep,
                         fieldProps->fields[fpId].editStep,
                         StringFromFormat("editStep @ fieldProp[%d]",
                                          fpId).asCharString());
        return false;
    }
};


// fieldProps.numFields


TEST(getRecordFieldProperties,
     fieldProps_withoutEditableFields_returnsAnEmptyStruct) {
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{*}b{#}c{^1}d\0"));
    BYTES_EQUAL(0, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_with1editableField_returnsNumFields1) {
    fieldProps = rw_getRecordFieldProperties(3, 0, STR8("a{&0}b\0"));
    BYTES_EQUAL(1, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_with1columnId_returns2fields) {
    fieldProps = rw_getRecordFieldProperties(3, 0, STR8("a{&0}{&0}b\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_withHiddenColumnId_returns1field) {
    fieldProps = rw_getRecordFieldProperties(3, 0, STR8("a{h&0}b\0"));
    BYTES_EQUAL(1, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_withFixedColumnId_returns0fields) {
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{f&1}b\0"));
    BYTES_EQUAL(0, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_withFixedIf_returns0fields_ifTrue) {
    BDB_setValue(0, 0, 1, 1);
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{?f&1}b{;}\0"));
    BYTES_EQUAL(0, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_withIf_returns1field_ifTrue) {
    BDB_setValue(3, 0, 0, 1);
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{?&1}b{:}c{;}\0"));
    BYTES_EQUAL(1, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_withColumnIdInTrueIfBranch_returns2fields) {
    BDB_setValue(0, 0, 1, 1);
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{?&1}{&2}{:}c{;}\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_withIf_returns0fields_ifFalse) {
    BDB_setValue(0, 0, 1, 0);
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{?&1}b{:}c{;}\0"));
    BYTES_EQUAL(0, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_withColumnIdInFalseIfBranch_returns1_ifFalse) {
    BDB_setValue(0, 0, 1, 0);
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{?&1}b{:}{&2}{;}\0"));
    BYTES_EQUAL(1, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_withFixedIfRhs_returns0fields_ifTrue) {
    BDB_setValue(0, 0, 1, 0);
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{?f&1==0}{:}{&2}{;}\0"));
    BYTES_EQUAL(0, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_withIfRhs_returns1field_ifTrue) {
    BDB_setValue(0, 0, 1, 2);
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{?&1==2}b{:}c{;}\0"));
    BYTES_EQUAL(1, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_withColumnIdInTrueIfRhsBranch_returns2fields) {
    BDB_setValue(0, 0, 1, 2);
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{?&1==2}{&2}{:}c{;}\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_withIfRhs_returns0fields_ifFalse) {
    BDB_setValue(0, 0, 1, 2);
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{?&1==3}b{:}c{;}\0"));
    BYTES_EQUAL(0, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_withColumnIdInFalseIfRhsBranch_returns1_ifFalse) {
    BDB_setValue(0, 0, 1, 2);
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{?&1==1}b{:}{&2}{;}\0"));
    BYTES_EQUAL(1, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_onHiddenColumn_returns1field) {
    fieldProps = rw_getRecordFieldProperties(3, 0, STR8("a{h&1}b\0"));
    BYTES_EQUAL(1, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_onIfColumn_returns1field_ifTrue) {
    BDB_setValue(0, 0, 1, 1);
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{?&1}b{:}c{;}\0"));
    BYTES_EQUAL(1, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     fieldProps_onIfColumnWithRhsCol_returns1field_ifTrue) {
    BDB_setValue(0, 0, 1, 1);
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{?&1>&2}b{:}c{;}\0"));
    BYTES_EQUAL(1, fieldProps->numFields);
}


TEST(getRecordFieldProperties,
     getRecordFieldProps_onFixedColumn_returns0Fields) {
    fieldProps = rw_getRecordFieldProperties(3, 0, STR8("a{f&7}b\0"));
    BYTES_EQUAL(0, fieldProps->numFields);
}


// fieldProps[].columnId


TEST(getRecordFieldProperties,
     withColumn0as1st_returnsCol0) {
    fieldProps = rw_getRecordFieldProperties(3, 0, STR8("a{&0}b\0"));
    FIELDPROPS_EQUAL(0, 2, 1, 0);
}


TEST(getRecordFieldProperties,
     withColumn0afterCol1_returnsCorrectCursorPos) {
    fieldProps = rw_getRecordFieldProperties(3, 0, STR8("a{&1}b{&0}\0"));
    FIELDPROPS_EQUAL(1, 3, 1, 0);
    FIELDPROPS_EQUAL(0, 6, 1, 1);
}


TEST(getRecordFieldProperties,
     withIfColumnId_returnsLhsColAndNextCursorPos) {
    fieldProps = rw_getRecordFieldProperties(3, 0, STR8("a{?&1<8}b{;}\0"));
    FIELDPROPS_EQUAL(1, 1, 1, 0);
}


TEST(getRecordFieldProperties,
     ifColumnCursorPos_isFirstPosOfNextToken) {
    fieldProps = rw_getRecordFieldProperties(3, 0, STR8("a{?&1<8}{&0}{;}\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
    FIELDPROPS_EQUAL(1, 1, 1, 0);
    FIELDPROPS_EQUAL(0, 2, 1, 1);
}


TEST(getRecordFieldProperties,
     hiddenColumnCursorPos_isFirstPosOfNextToken) {
    fieldProps = rw_getRecordFieldProperties(3, 0, STR8("a{h&0}{&1}b\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
    FIELDPROPS_EQUAL(0, 1, 1, 0);
    FIELDPROPS_EQUAL(1, 3, 1, 1);
}


// columnId &i/1, &i/2


TEST(getRecordFieldProperties,
     withoutEditPer_on4digitColumn_returnsCursorPos4andNextIs5) {
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{&1}{&0}b\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
    FIELDPROPS_EQUAL(1, 4, 1, 0);
    FIELDPROPS_EQUAL(0, 5, 1, 1); // 2nd token
}


// note: range table3, column0 is 0-99
TEST(getRecordFieldProperties,
     editPer1on2digitColumn_returns2fieldsOf1CursorPos) {
    fieldProps = rw_getRecordFieldProperties(3, 0, STR8("a{&0/1}{&1}b\0"));
    BYTES_EQUAL(3, fieldProps->numFields);
    FIELDPROPS_EQUAL(0, 1, 10, 0);
    FIELDPROPS_EQUAL(0, 2, 1, 1);
    FIELDPROPS_EQUAL(1, 5, 1, 2); // 2nd token
}


// note: range table3, column1 is 0-200
TEST(getRecordFieldProperties,
     fieldProps_withEditPer1on3digitColumn_returns3fields) {
    fieldProps = rw_getRecordFieldProperties(3, 0, STR8("a{&1/1}{&0}b\0"));
    BYTES_EQUAL(4, fieldProps->numFields);
    FIELDPROPS_EQUAL(1, 1, 100, 0);
    FIELDPROPS_EQUAL(1, 2, 10, 1);
    FIELDPROPS_EQUAL(1, 3, 1, 2);
    FIELDPROPS_EQUAL(0, 5, 1, 3); // 2nd token
}


// note: range table0, column1 is 0-4000
TEST(getRecordFieldProperties,
     fieldProps_withEditPer1on4digitColumn_returns4fields) {
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{&1/1}{&0}b\0"));
    BYTES_EQUAL(5, fieldProps->numFields);
    FIELDPROPS_EQUAL(1, 1, 1000, 0);
    FIELDPROPS_EQUAL(1, 2, 100, 1);
    FIELDPROPS_EQUAL(1, 3, 10, 2);
    FIELDPROPS_EQUAL(1, 4, 1, 3);
    FIELDPROPS_EQUAL(0, 5, 1, 4); // 2nd token
}


// note: range table3, column1 is 0-200
TEST(getRecordFieldProperties,
     fieldProps_withEditPer2on3digitColumn_returns2fields) {
    fieldProps = rw_getRecordFieldProperties(3, 0, STR8("a{&1/2}b\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
    FIELDPROPS_EQUAL(1, 1, 100, 0);
    FIELDPROPS_EQUAL(1, 3, 1, 1);
}


TEST(getRecordFieldProperties,
     fieldProps_withEditPer2on4digitColumn_returns2fields) {
    fieldProps = rw_getRecordFieldProperties(0, 0, STR8("a{&1/2}b\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
    FIELDPROPS_EQUAL(1, 2, 100, 0);
    FIELDPROPS_EQUAL(1, 4, 1, 1);
}


// string


TEST(getRecordFieldProperties,
     fieldProps_ofString_returns1fieldForEachCharacter) {
    fieldProps = rw_getRecordFieldProperties(2, 0, STR8(" abc{&7}{&0}d\0"));
    BYTES_EQUAL(5, fieldProps->numFields);
    FIELDPROPS_EQUAL(1, 4, 1, 0);
    FIELDPROPS_EQUAL(2, 5, 1, 1);
    FIELDPROPS_EQUAL(3, 6, 1, 2);
    FIELDPROPS_EQUAL(4, 7, 1, 3);
    FIELDPROPS_EQUAL(0, 10, 1, 4);
}


// char


TEST(getRecordFieldProperties,
     fieldProps_ofChar_returns1fieldOf1char) {
    fieldProps = rw_getRecordFieldProperties(2, 0, STR8("a{&3}{&2}b\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
    FIELDPROPS_EQUAL(3, 1, 1, 0);
    FIELDPROPS_EQUAL(2, 2, 1, 1);
}


// decimal


TEST(getRecordFieldProperties,
     ofDecimal_returns1fieldInclPointCursorPos) {
    fieldProps = rw_getRecordFieldProperties(1, 0, STR8("a{&4}{&1}b\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
    FIELDPROPS_EQUAL(4, 4, 1, 0);
    FIELDPROPS_EQUAL(1, 7, 1, 1);
}


TEST(getRecordFieldProperties,
     ofDecimal_withShiftGtNumDigits_returns1fieldInclPointCursorPos1) {
    fieldProps = rw_getRecordFieldProperties(1, 0, STR8("a{&2}{&1}b\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
    FIELDPROPS_EQUAL(2, 6, 1, 0);
    FIELDPROPS_EQUAL(1, 9, 1, 1);
}


// BDB_COLUMN_TXT_LIST


TEST(getRecordFieldProperties,
     ofTxtList_returns1fieldWithCursorPosAtStart) {
    BDB_setValue(1, 0, 0, 0); // recordDef0
    fieldProps = rw_getRecordFieldProperties(1, 0, STR8("a{&5}{&1}b\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
    FIELDPROPS_EQUAL(5, 1, 1, 0);
    FIELDPROPS_EQUAL(1, 7, 1, 1); // 7 = 1 + 4 + 3 - 1
}


// BDB_COLUMN_TXT_LIST_VIRT


TEST(getRecordFieldProperties,
     ofTxtListClone_returns1fieldWithCursorPosAtStart) {
    BDB_setValue(1, 0, 0, 1); // recordDef1
    fieldProps = rw_getRecordFieldProperties(1, 0, STR8("a{&5}{&1}b\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
    FIELDPROPS_EQUAL(0, 1, 1, 0); // columnId == 0, because valueCol = 0
    FIELDPROPS_EQUAL(1, 5, 1, 1); // 5 = 1 + 4 + 1 - 1, because len(valCol = 1)
}


// BDB_COLUMN_REFERENCE


TEST(getRecordFieldProperties,
     ofReference_returns1fieldWithCursorPosAtStart) {
    BDB_setValue(1, 0, 0, 1); // recordDef1
    fieldProps = rw_getRecordFieldProperties(1, 0, STR8("a{&2}{&1}b\0"));
    BYTES_EQUAL(2, fieldProps->numFields);
    FIELDPROPS_EQUAL(2, 1, 1, 0);
    FIELDPROPS_EQUAL(1, 6, 1, 1); // 6 = 1 + 4 + 2 - 1
}



/*TODO:
 * getRecordFieldProperties: TXT_LIST_COPY?
 *
 * make generic get(max)Length() function
 */



TEST_GROUP(writeRecordWithFormat) {
    void setup() {
        eeClear();
        BDB_openDataBase(&dbaseDef, WriteBuffer, BUFFER_SIZE, getTxt);
    }

    void teardown() {
        BDB_closeDataBase();
    }
};


TEST(writeRecordWithFormat,
     writeValueOfPercentageReturnsPercentage) {
    BDB_setValue(1, 0, 0, 1); // set recordType
    BDB_setValue(1, 0, 3, 10);
    rw_writeRecordWithFormat(1, 0, STR8("a{&3%}b\n"));
    STRNCMP_EQUAL("a 40b", (char*)WriteBuffer, 5);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_writesPlainText) {
    rw_writeRecordWithFormat(0, 0, STR8("text\n"));
    STRNCMP_EQUAL("text", (char*)WriteBuffer, 4);
}


TEST(writeRecordWithFormat,
     writeRecordWithTrueIf_writesIfTrueText) {
    BDB_setValue(0, 0, 1, 1);
    rw_writeRecordWithFormat(0, 0, STR8("{?&1}true{:}false{;} "));
    STRNCMP_EQUAL("true ", (char*)WriteBuffer, 5);
}


TEST(writeRecordWithFormat,
     writeRecordWithFalseIf_writesIfFalseText) {
    BDB_setValue(0, 0, 1, 0);
    rw_writeRecordWithFormat(0, 0, STR8("{?&1}true{:}false{;} "));
    STRNCMP_EQUAL("false ", (char*)WriteBuffer, 6);
}


TEST(writeRecordWithFormat,
     writeRecordWithFalseIfCondition_writesIfFalseText) {
    BDB_setValue(0, 0, 1, 0);
    rw_writeRecordWithFormat(0, 0, STR8("{?&1}true{:}false{;} "));
    STRNCMP_EQUAL("false ", (char*)WriteBuffer, 5);
}


TEST(writeRecordWithFormat,
     writeRecordWithTrueIfCondition_writesIfTrueText) {
    BDB_setValue(0, 0, 1, 2);
    rw_writeRecordWithFormat(0, 0, STR8("{?&1}true{:}false{;} "));
    STRNCMP_EQUAL("true ", (char*)WriteBuffer, 5);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_withoutElse_writesIfTrueTextWhenTrue) {
    BDB_setValue(0, 0, 1, 1);
    rw_writeRecordWithFormat(0, 0, STR8("{?&1}true{;} "));
    STRNCMP_EQUAL("true ", (char*)WriteBuffer, 5);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_withoutElse_writesNoTextWhenFalse) {
    BDB_setValue(0, 0, 1, 0);
    rw_writeRecordWithFormat(0, 0, STR8("{?&1}true{;} "));
    STRNCMP_EQUAL("     ", (char*)WriteBuffer, 5);
}


TEST(writeRecordWithFormat,
     writeRecordWithNumRecordsWithoutLeading0_writesNumRecords) {
    rw_writeRecordWithFormat(1, 0, STR8("{*}\n"));
    STRNCMP_EQUAL(" 1", (char*)WriteBuffer, 2);
}


TEST(writeRecordWithFormat,
     writeRecordWithNumRecordsWithLeading0_writesNumRecords) {
    rw_writeRecordWithFormat(1, 0, STR8("{o*}\n"));
    STRNCMP_EQUAL("01", (char*)WriteBuffer, 2);
}


TEST(writeRecordWithFormat,
     writeRecordWithRecordId_withoutLeading0_writesRecordId) {
    BDB_insertRecordAfter(1, 0);
    BDB_insertRecordAfter(1, 0);
    rw_writeRecordWithFormat(1, 2, STR8("{#}\n"));
    STRNCMP_EQUAL(" 2", (char*)WriteBuffer, 2);
}


TEST(writeRecordWithFormat,
     writeRecordWithRecordId_withLeading0_writesRecordId) {
    rw_writeRecordWithFormat(1, 0, STR8("{o#}\n"));
    STRNCMP_EQUAL("00", (char*)WriteBuffer, 2);
}


TEST(writeRecordWithFormat,
     writeRecordWithColumnId_withoutLeading0_writesRecordValue) {
    BDB_setValue(0, 0, 1, 412);
    rw_writeRecordWithFormat(0, 0, STR8("{&1}\n"));
    STRNCMP_EQUAL(" 412 ", (char*)WriteBuffer, 4);
}


TEST(writeRecordWithFormat,
     writeRecordWithColumnId_withLeading0_writesRecordValue) {
    BDB_setValue(0, 0, 1, 412);
    rw_writeRecordWithFormat(0, 0, STR8("{o&1}\n"));
    STRNCMP_EQUAL("0412 ", (char*)WriteBuffer, 4);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_padsWithTrailingSpacesUpToMaxStringBufferSize) {
    rw_writeRecordWithFormat(0, 0, STR8("text\0"));
    STRNCMP_EQUAL("text                ", (char*)WriteBuffer, 20);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_writesDecimalWithAndWithoutLeading0) {
    BDB_setValue(1, 0, 2, 15);
    BDB_setValue(1, 0, 4, 75);
    rw_writeRecordWithFormat(1, 0, STR8("{&4}-{o&4}-{&2}\0"));
    STRNCMP_EQUAL(" 7.5-07.5-0.0015    ", (char*)WriteBuffer, 20);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_withMaxVal99andOffset1_takes3digits) {
    rw_writeRecordWithFormat(3, 0, STR8("a{&0+}b\0"));
    STRNCMP_EQUAL("a 25b", (char*)WriteBuffer, 5);
}


// txt


TEST(writeRecordWithFormat,
     writeTxtList_shortestValueTakesLengthOfLongest) {
    BDB_setValue(1, 0, 0, 0);
    BDB_setValue(1, 0, 5, 0);
    rw_writeRecordWithFormat(1, 0, STR8("x{&5}x\0"));
    STRNCMP_EQUAL("xno  x", (char*)WriteBuffer, 6);
}


// if literal


TEST(writeRecordWithFormat,
     writeRecordWithFormat_withIfEqLiteral_writesFirstOptionWhenTrue) {
    BDB_setValue(1, 0, 1, 0);
    rw_writeRecordWithFormat(1, 0, STR8("|{?&1==0}n/a{:}S{o&1}{;}|\0"));
    STRNCMP_EQUAL("|n/a|               ", (char*)WriteBuffer, 20);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_withIfLiteral_writesSecondOptionWhenFalse) {
    BDB_setValue(1, 0, 1, 1);
    rw_writeRecordWithFormat(1, 0, STR8("|{?&1==0}n/a{:}S{o&1}{;}|\0"));
    STRNCMP_EQUAL("|S001|              ", (char*)WriteBuffer, 20);
}


// if other columnId


TEST(writeRecordWithFormat,
     writeRecordWithFormat_withIfOtherColumnIdWorks) {
    BDB_setValue(1, 0, 1, 3);
    BDB_setValue(1, 0, 2, 3);
    rw_writeRecordWithFormat(1, 0, STR8("{?&1==&2}T{:}F{;}\0"));
    STRNCMP_EQUAL("T", (char*)WriteBuffer, 1);
}


// if recordId


TEST(writeRecordWithFormat,
     writeRecordWithFormat_withRecordIdWorks) {
    BDB_insertRecordAfter(1, 0);
    BDB_insertRecordAfter(1, 0);
    BDB_setValue(1, 2, 1, 2);
    rw_writeRecordWithFormat(1, 2, STR8("{?&1==#}T{:}F{;}\0"));
    STRNCMP_EQUAL("T", (char*)WriteBuffer, 1);
}


// operators


TEST(writeRecordWithFormat,
     writeRecordWithFormat_withNEoperatorWorks) {
    BDB_setValue(1, 0, 1, 5);
    rw_writeRecordWithFormat(1, 0, STR8("{?&1!=0}T{;}|{?&1!=5}F{;}\0"));
    STRNCMP_EQUAL("T|                  ", (char*)WriteBuffer, 20);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_withGEoperatorWorks) {
    BDB_setValue(1, 0, 1, 5);
    rw_writeRecordWithFormat(1, 0, STR8("{?&1>=5}T{;}|{?&1>=6}F{;}\0"));
    STRNCMP_EQUAL("T|                  ", (char*)WriteBuffer, 20);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_withGToperatorWorks) {
    BDB_setValue(1, 0, 1, 5);
    rw_writeRecordWithFormat(1, 0, STR8("{?&1>4}T{;}|{?&1>5}F{;}\0"));
    STRNCMP_EQUAL("T|                   ", (char*)WriteBuffer, 20);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_withLEoperatorWorks) {
    BDB_setValue(1, 0, 1, 5);
    rw_writeRecordWithFormat(1, 0, STR8("{?&1<=5}T{;}|{?&1<=4}F{;}\0"));
    STRNCMP_EQUAL("T|                  ", (char*)WriteBuffer, 20);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_withLToperatorWorks) {
    BDB_setValue(1, 0, 1, 5);
    rw_writeRecordWithFormat(1, 0, STR8("{?&1<6}T{;}|{?&1<5}F{;}\0"));
    STRNCMP_EQUAL("T|                   ", (char*)WriteBuffer, 20);
}


// special values


TEST(writeRecordWithFormat,
     writeRecordWithFormat_recordIdPlusWorks) {
    BDB_insertRecordAfter(1, 0);
    BDB_insertRecordAfter(1, 0);
    rw_writeRecordWithFormat(1, 2, STR8("{o#+}\0"));
    STRNCMP_EQUAL("03                  ", (char*)WriteBuffer, 20);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_asteriskShowsTotalNumberOfRecords) {
    BDB_insertRecordAfter(1, 0);
    BDB_insertRecordAfter(1, 0);
    rw_writeRecordWithFormat(1, 0, STR8("{o*}\0"));
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_asHexShowsHexaDecimalFormat) {
    BDB_setValue(0, 0, 1, 14);
    rw_writeRecordWithFormat(0, 0, STR8("{&1x}\0"));
    STRNCMP_EQUAL("00E ", (char*)WriteBuffer, 4);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_hiddenColumnId_isInvisible) {
    rw_writeRecordWithFormat(0, 0, STR8("a{h&1}b\0"));
    STRNCMP_EQUAL("ab", (char*)WriteBuffer, 2);
}


TEST(writeRecordWithFormat,
     writeRecordWithFormat_versionInfoIsShown) {
    rw_writeRecordWithFormat(0, 0, STR8("v{>}.{<} \0"));
    STRNCMP_EQUAL("v12.34 ", (char*)WriteBuffer, 7);
}
