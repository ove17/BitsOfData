// RecordWriter.c

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <assert.h>

#include "BitsOfData.h"
#include "BitsOfDataTypes.h"

#include "MathUtils.h"

#include "RecordWriter.h"
#include "TemplateLanguage.h"
#include "WriteValues.h"
#include "RecordStore.h"
#include "DbaseEngine.h"


#define NOTHING_TO_SKIP 0xFF

static uint8_t SkipFromTokenId = NOTHING_TO_SKIP;
static uint8_t SkipToTokenId = 0;
static BDB_recordFieldPropertiesT FieldProps;
static BDB_txtHandlerFunction GetTxtPtr = NULL;


BDB_txtHandlerFunction rw_getTxtPtrFn(void) {
    return GetTxtPtr;
}


void rw_setTxtPtrFn(BDB_txtHandlerFunction getTxtPtr) {
    GetTxtPtr = getTxtPtr;
}


static uint8_t getMaxLengthFromTxtList(const uint8_t* const txtList,
                                       const uint8_t listSize) {
    uint8_t maxLength = 0;
    for (uint8_t i = 0; i < listSize; i++) {
        const char8 **dummyPtr = NULL;
        const uint8_t index = txtList[i];
        const uint8_t length = GetTxtPtr(dummyPtr, index);
        if (length > maxLength) {
            maxLength = length;
        }
    }
    return maxLength;
}


/* NOTE: listSize comes from txtListColDef because it cannot be defined in
 *  valueColumnDef as that is a virtual column in case colType is
 *  BDB_COLUMN_TXT_LIST_VIRT
 * It is the responsibility of the caller to make sure valueColDef->maxValue
 *  matches the size of the list in txtListColDef.
 */
static void writeTxtListValue(const BDB_columnT *valueColDef,
                              const BDB_columnT *txtListColDef,
                              const uint16_t value) {
    assert(GetTxtPtr != NULL); // column relies on static text
    const uint8_t listSize = (uint8_t)valueColDef->maxValue + 1;
    const uint8_t maxLen = getMaxLengthFromTxtList(txtListColDef->txtLst.strings,
                                                   listSize);
    const char8 *textFromList = NULL;
    GetTxtPtr(&textFromList, txtListColDef->txtLst.strings[value]);
    wv_writeTxt(textFromList, maxLen);
}


void rw_writeValue(const uint8_t tableId,
                   const uint8_t recordId,
                   const uint8_t columnId,
                   const tl_valuePropT properties) {
    const bool leading0 = properties.leading0;
    const uint16_t value = BDB_getValue(tableId, recordId, columnId);
    const BDB_columnT* columnDef = de_getColumnDef(tableId, recordId, columnId);
    switch(columnDef->colType) {

        case BDB_COLUMN_INTEGER : {
            uint16_t maxValue = columnDef->maxValue;
            if (properties.asHex) {
                wv_writeHex(value, maxValue);
            } else if (properties.asPercentage) {
                wv_writeInteger((100 * value)/maxValue, 100, leading0);
            } else {
                const bool offset1 = properties.offset1;
                if (offset1) maxValue += 1;
                wv_writeInteger(value + offset1, maxValue, leading0);
            }
            break;
        }
        case BDB_COLUMN_DECIMAL : {
            const uint16_t maxValue = columnDef->maxValue;
            wv_writeDecimal(value, maxValue, columnDef->dec.shift, leading0);
            break;
        }
        case BDB_COLUMN_TXT_LIST : {
            writeTxtListValue(columnDef, columnDef, value);
            break;
        }
        case BDB_COLUMN_TXT_LIST_REF : {
            // write value of the current column, using properties of another
            //  (table, record,) column
            const BDB_columnT* altColumnDef = de_getAltColumnDef(tableId,
                                                                 recordId,
                                                                 columnDef);
            writeTxtListValue(altColumnDef, altColumnDef, value);
            break;
        }
        case BDB_COLUMN_TXT_LIST_VIRT : {
            // write the value of another column using the properties of the
            //  current column
            const uint8_t valueColumn = columnDef->txtLstVirt.valCol;
            const uint16_t newValue = BDB_getValue(tableId,
                                                   recordId,
                                                   valueColumn);
            const BDB_recordT* recordDef = de_getRecordDef(tableId, recordId);
            const BDB_columnT * valueColDef = &recordDef->columns[valueColumn];
            writeTxtListValue(valueColDef, columnDef, newValue);
            break;
        }
        case BDB_COLUMN_CHAR : {
            wv_writeChar((uint8_t)value, columnDef->chr.set);
            break;
        }
        case BDB_COLUMN_STRING : {
            for (uint8_t c = 0; c < columnDef->str.length; c++) {
                const uint8_t charCol = columnDef->str.firstChar + c;
                rw_writeValue(tableId, recordId, charCol, properties);
            }
            break;
        }
        case BDB_COLUMN_CHILD_TABLE : {
            const uint16_t maxNumRecords =
                                de_getDbaseDef()->tables[value].maxNumRecords;
            const uint8_t numRecords = rs_getNumRecords((uint8_t)value);
            wv_writeInteger(numRecords, maxNumRecords, false);
            break;
        }
        case BDB_COLUMN_REFERENCE : {
            const uint8_t refTableId = columnDef->ref.tableId;
            const uint8_t refColumnId = columnDef->ref.columnId;
            if (refTableId == BDB_SELF_REFERENCE
                    || de_isRecordTypeColumn(refTableId, refColumnId)) {
                uint16_t maxValue = columnDef->maxValue;
                const bool offset1 = properties.offset1;
                if (offset1) maxValue += 1;
                wv_writeInteger(value + offset1,  maxValue, leading0);
            } else {
                const uint8_t refRecordId = (uint8_t)value;
                rw_writeValue(refTableId, refRecordId, refColumnId, properties);
            }
            break;
        }
        case BDB_COLUMN_VIRTUAL : {
            uint8_t virtTable = tableId;
            uint8_t virtRecord = recordId;
            uint8_t virtColumn = columnId;
            de_resolveVirtualColumn(&virtTable, &virtRecord, &virtColumn);
            rw_writeValue(virtTable, virtRecord, virtColumn, properties);
            break;
        }
        default :
            assert(0 && "Invalid column type");
    }
}


static void setBranchToSkip(uint8_t *tokenId,
                            const tl_tokenT token,
                            const bool condition) {
    if (condition) {
        // prepare for skipping false branch later
        SkipFromTokenId = token.lhs.elseIndex;
        SkipToTokenId = token.lhs.endIndex;
    } else {
        // skip true branch directly
        *tokenId = token.lhs.elseIndex - 1;
    }
}


static uint8_t increaseTokenId(uint8_t tokenId) {
    tokenId++;
    if (tokenId >= SkipFromTokenId) {
        tokenId = SkipToTokenId;
        SkipFromTokenId = NOTHING_TO_SKIP;
    }
    return tokenId;
}


static uint16_t evaluateTokenValue(const tl_tokenT *token,
                                   const uint8_t tableId,
                                   const uint8_t recordId) {
    const tl_valueTypeT valueType = token->valType;
    switch (valueType) {
        case tl_value_literal :
            return token->value;
        case tl_value_column_id : {
            const uint8_t columnId = token->value;
            return BDB_getValue(tableId, recordId, columnId);
        }
        case tl_value_record_id :
            return recordId;
        default :
            assert(0 && "invalid tokenValue type");
    }
    return 0;
}


static bool evaluateCondition(const uint8_t tableId,
                              const uint8_t recordId,
                              uint8_t *tokenId,
                              const tl_tokenT *tokens) {
    tl_tokenT token = tokens[*tokenId];
    tl_tokenT nextToken = tokens[*tokenId + 1];
    const uint8_t columnId = token.value;
    const uint16_t value = BDB_getValue(tableId, recordId, columnId);
    if (nextToken.type != tl_if_rhs) {
        return value;
    }
    *tokenId += 1; // skip rhs
    const ou_operatorT ifOperator = nextToken.rhs.ifOperator;
    const uint16_t number = evaluateTokenValue(&nextToken, tableId, recordId);
    return ou_evalCondition(value, ifOperator, number);
}


static void writeRecordID(const uint8_t tableId,
                          uint8_t recordId,
                          const tl_valuePropT properties) {
    const uint16_t maxNumRecords = de_getMaxNumRecords(tableId);
    if (properties.offset1) {
        recordId++;
    }
    wv_writeInteger(recordId, maxNumRecords, properties.leading0);
}


static void writeNumRecords(const uint8_t tableId,
                            const tl_valuePropT properties) {
    const uint16_t maxNumRecords = de_getMaxNumRecords(tableId);
    const uint8_t numRecords = rs_getNumRecords(tableId);
    wv_writeInteger(numRecords, maxNumRecords, properties.leading0);
}


static void writeVersion(const uint8_t version,
                         const tl_valuePropT properties) {
    wv_writeInteger(version, version, properties.leading0);
}


static void writeTokenValue(const tl_tokenT *token,
                            const uint8_t tableId,
                            const uint8_t recordId) {
    const tl_valuePropT *properties = &token->properties;
    const uint8_t columnId = token->value;
    switch(token->valType) {
        case tl_value_parent_column_id : {
            const uint8_t recId = BDB_getParentRecord(tableId);
            rw_writeValue(de_getParentTableId(), recId, columnId, *properties);
            break;
        }
        case tl_value_column_id :
            rw_writeValue(tableId, recordId, columnId, *properties);
            break;
        case tl_value_record_id :
            writeRecordID(tableId, recordId, *properties);
            break;
        case tl_value_num_records :
            writeNumRecords(tableId, *properties);
            break;
        case tl_value_version_major :
            writeVersion(rs_getFwVersionMajor(), *properties);
            break;
        case tl_value_version_minor :
            writeVersion(rs_getFwVersionMinor(), *properties);
            break;
        default :
            break;
    }
}


/* token interpreter
 * assumes token syntax is correct
 */
void rw_writeRecordWithFormat(const uint8_t tableId,
                              const uint8_t recordId,
                              const char8 *txtFormat) {
    const tl_tokenT *tokens = tl_parseFormat(txtFormat);
    wv_setCursorPosition(0);
    uint8_t tokenId = 0;
    while (tokenId < tl_MAX_NUM_TOKENS) {
        const tl_tokenT token = tokens[tokenId];
        switch (token.type) {

            case tl_text : {
                const uint8_t start = token.text.start;
                const uint8_t length = token.text.length;
                wv_writeTxt(txtFormat + start, length);
                break;
            }
            case tl_value :
                if (!token.properties.isHidden) {
                    writeTokenValue(&token, tableId, recordId);
                }
                break;

            case tl_if_lhs : {
                const bool condition = evaluateCondition(tableId, recordId,
                                                         &tokenId, tokens);
                setBranchToSkip(&tokenId, token, condition);
                break;
            }
            case tl_invalid :
                tokenId = tl_MAX_NUM_TOKENS;
                break;

            default :
                assert(0 && "invalid token type");
        }
        tokenId = increaseTokenId(tokenId);
    }
    const uint8_t maxLen = wv_getWriteBufferSize();
    while (wv_getCursorPosition() < maxLen) {
        wv_writeTxt((const char8*)" ", 1); // pad with spaces
    }
}


static uint8_t maxLengthInTxtList(const BDB_columnT *columnDef) {
    const uint8_t listSize = (uint8_t)columnDef->maxValue + 1;
    return getMaxLengthFromTxtList(columnDef->txtLst.strings, listSize);
}


static uint8_t maxLengthInTxtListVirt(const uint8_t tableId,
                                      const uint8_t recordId,
                                      const BDB_columnT *columnDef) {
    const uint8_t columnId = columnDef->txtLstVirt.valCol;
    const BDB_recordT* recordDef = de_getRecordDef(tableId, recordId);
    const BDB_columnT * listColDef = &recordDef->columns[columnId];
    const uint8_t listSize = (uint8_t)listColDef->maxValue + 1;
    return getMaxLengthFromTxtList(columnDef->txtLstVirt.strings, listSize);
}


static uint8_t maxLengthOfInteger(const BDB_columnT *columnDef) {
    const uint16_t maxValue = columnDef->maxValue;
    return mu_getNumDigits(maxValue);
}


static uint8_t maxLengthOfDecimal(const BDB_columnT *columnDef) {
    const uint16_t maxValue = columnDef->maxValue;
    const uint8_t shift = columnDef->dec.shift;
    return wv_getDecimalLength(maxValue, shift);
}


static uint8_t getMaxLenOf(const uint8_t tableId,
                           const uint8_t recordId,
                           const uint8_t columnId) {
    const BDB_columnT* columnDef = de_getColumnDef(tableId, recordId, columnId);
    switch (columnDef->colType) {
        case BDB_COLUMN_INTEGER :
            return maxLengthOfInteger(columnDef);
        case BDB_COLUMN_STRING :
            return columnDef->str.length;
        case BDB_COLUMN_CHAR :
            return 1;
        case BDB_COLUMN_DECIMAL :
            return maxLengthOfDecimal(columnDef);
        case BDB_COLUMN_TXT_LIST :
            return maxLengthInTxtList(columnDef);
        case BDB_COLUMN_TXT_LIST_VIRT :
            return maxLengthInTxtListVirt(tableId, recordId, columnDef);
        case BDB_COLUMN_REFERENCE :
            // reference of reference not allowed
            break;
        default :
            break;
    }
    assert(0 && "invalid column type");
    return 0;
}


static uint8_t maxLengthOfReference(const BDB_columnT *columnDef) {
    const uint8_t refTabId = columnDef->ref.tableId;
    const uint8_t refColId = columnDef->ref.columnId;
    const uint8_t refRecId = 0; // TODO: is this always 0?
    return getMaxLenOf(refTabId, refRecId, refColId);
}


static void setFieldProps(uint8_t fieldId,
                          const uint8_t columnId,
                          const uint8_t cursorPos,
                          const uint16_t editStep) {
    FieldProps.fields[fieldId].columnId = columnId;
    FieldProps.fields[fieldId].cursorPos = cursorPos;
    FieldProps.fields[fieldId].editStep = editStep;
}


static void processValueToken(const tl_tokenT token,
                              const uint8_t tableId,
                              const uint8_t recordId,
                              uint8_t *fieldId,
                              uint8_t *cursorPos) {
    if (token.valType != tl_value_column_id
            || token.properties.isFixed) {
        return;
    }
    uint8_t columnId = token.value;
    if (token.properties.isHidden) {
        setFieldProps(*fieldId, columnId, *cursorPos, 1);
        *fieldId += 1;
        return;
    }
    const BDB_columnT* columnDef = de_getColumnDef(tableId,
                                                   recordId,
                                                   columnId);
    switch (columnDef->colType) {
        case BDB_COLUMN_STRING : {
            const uint8_t maxLen = columnDef->str.length;
            const uint8_t char0 = columnDef->str.firstChar;
            for (uint8_t i = 0; i < maxLen; i++) {
                setFieldProps((*fieldId)++, char0 + i, (*cursorPos)++, 1);
            }
            break;
        }
        case BDB_COLUMN_CHAR : {
            setFieldProps((*fieldId)++, columnId, (*cursorPos)++, 1);
            break;
        }
        case BDB_COLUMN_DECIMAL : {
            const uint8_t maxLen = maxLengthOfDecimal(columnDef);
            *cursorPos += maxLen - 1;
            setFieldProps((*fieldId)++, columnId, (*cursorPos)++, 1);
            break;
        }
        case BDB_COLUMN_TXT_LIST : {
            const uint8_t maxLen = maxLengthInTxtList(columnDef);
            setFieldProps((*fieldId)++, columnId, *cursorPos, 1);
            *cursorPos += maxLen;
            break;
        }
        case BDB_COLUMN_TXT_LIST_VIRT : {
            const uint8_t valCol = columnDef->txtLstVirt.valCol;
            const uint8_t maxLen = maxLengthInTxtListVirt(tableId, recordId,
                                                          columnDef);
            setFieldProps((*fieldId)++, valCol, *cursorPos, 1);
            *cursorPos += maxLen;
            break;
        }
        case BDB_COLUMN_REFERENCE : {
            const uint8_t maxLen = maxLengthOfReference(columnDef);
            setFieldProps((*fieldId)++, columnId, *cursorPos, 1);
            *cursorPos += maxLen;
            break;
        }
        case BDB_COLUMN_INTEGER : {
            const uint8_t editPer = token.val.editPer;
            const uint8_t maxLen = maxLengthOfInteger(columnDef);
            *cursorPos += maxLen - 1;
            if (editPer == 0) {
                setFieldProps((*fieldId)++, columnId, (*cursorPos)++, 1);
                break;
            }

            uint8_t numEditPos = maxLen / editPer;
            const bool remainder = maxLen % editPer;
            if (remainder) numEditPos++;
            uint16_t editStep = 1;
            uint8_t fld = numEditPos;
            while (fld > 0) { // reversed traversal!
                fld--;
                uint8_t cursor = (*cursorPos) -
                (maxLen - editPer * (fld + 1) + remainder);
                setFieldProps(*fieldId + fld, columnId, cursor, editStep);
                editStep *= (editPer == 2) ? 100 : 10;
            }
            *cursorPos += 1;
            *fieldId += numEditPos;
            break;
        }
        case BDB_COLUMN_CHILD_TABLE :
        default :
            break;
    }

}



/* This function:
 *  - counts number of editable fields
 *  - for each field it determines:
 *      - columnId
 *      - editStep
 *      - cursorPos
 */
BDB_recordFieldPropertiesT
*rw_getRecordFieldProperties(const uint8_t tableId,
                             const uint8_t recordId,
                             const char8 *txtFormat) {
    const tl_tokenT *tokens = tl_parseFormat(txtFormat);
    uint8_t fieldId = 0;
    uint8_t tokenId = 0;
    uint8_t cursorPos = 0;
    while (tokenId < tl_MAX_NUM_TOKENS) {
        tl_tokenT token = tokens[tokenId];
        switch(token.type) {
            case tl_invalid :
                tokenId = tl_MAX_NUM_TOKENS;
                break;
            case tl_text :
                cursorPos += token.text.length;
                break;
            case tl_if_lhs : {
                const bool condition = evaluateCondition(tableId, recordId,
                                                         &tokenId, tokens);
                setBranchToSkip(&tokenId, token, condition);
                if (condition && !token.properties.isFixed) {
                    const uint8_t columnId = token.value;
                    setFieldProps(fieldId++, columnId, cursorPos, 1);
                }
                break;
            }
            case tl_value :
                processValueToken(token, tableId, recordId, &fieldId, &cursorPos);
                break;
            case tl_if_rhs : // nothing to process
                break;
            default :
                assert(0 && "invalide token type");
                break;
        }
        tokenId = increaseTokenId(tokenId);
    }
    FieldProps.numFields = fieldId;
    return &FieldProps;
}
