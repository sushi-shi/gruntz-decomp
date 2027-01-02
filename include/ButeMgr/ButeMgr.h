#if !defined(_BUTEMGR_H_)
#define _BUTEMGR_H_

#include <rva.h>

#include <ButeMgr/ARange.h>
#include <ButeMgr/AVector.h>
#include <CryptMgr/CryptMgr.h>
#include <Enums.h>
#include <RezMgr/rezmgr.h>
#include <ZTools/Error.h>
#include <ZTools/PTree.h>

#include <float.h>
#include <fstream.h>
#include <limits.h>
#include <stdlib.h>
#include <strstrea.h>

class CButeMgr {
public:
    GZ_ENUM_BEGIN(SymTypes)
        IntType,
        DwordType,
        DoubleType,
        FloatType,
        StringType,
        RectType,
        PointType,
        VectorType,
        RangeType
    GZ_ENUM_END(SymTypes)

    class CSymTabItem {
    public:
        SymTypes SymType;

        CSymTabItem(SymTypes t, int val) {
            SymType = t;
            data.i = new int(val);
        }
        CSymTabItem(SymTypes t, DWORD val) {
            SymType = t;
            data.dw = new DWORD(val);
        }
        CSymTabItem(SymTypes t, float val) {
            SymType = t;
            data.f = new float(val);
        }
        CSymTabItem(SymTypes t, double val) {
            SymType = t;
            data.d = new double(val);
        }
        CSymTabItem(SymTypes t, const CString& val) {
            SymType = t;
            data.s = new CString(val);
        }
        CSymTabItem(SymTypes t, const CRect& val) {
            SymType = t;
            data.r = new CRect(val);
        }
        CSymTabItem(SymTypes t, const CPoint& val) {
            SymType = t;
            data.point = new CPoint(val);
        }
        CSymTabItem(SymTypes t, const CAVector& val) {
            SymType = t;
            data.v = new CAVector(val);
        }
        CSymTabItem(SymTypes t, const CARange& val) {
            SymType = t;
            data.range = new CARange(val);
        }

        RVA(0x00172040, 0x120)
        const CSymTabItem& operator=(const CSymTabItem& sti) {
            switch (SymType) {
                case IntType:
                    *data.i = *sti.data.i;
                    break;
                case DwordType:
                    *data.dw = *sti.data.dw;
                    break;
                case DoubleType:
                    *data.d = *sti.data.d;
                    break;
                case FloatType:
                    *data.f = *sti.data.f;
                    break;
                case StringType:
                    *data.s = *sti.data.s;
                    break;
                case RectType:
                    *data.r = *sti.data.r;
                    break;
                case PointType:
                    *data.point = *sti.data.point;
                    break;
                case VectorType:
                    *data.v = *sti.data.v;
                    break;
                case RangeType:
                    *data.range = *sti.data.range;
                    break;
            }
            return *this;
        }

        ~CSymTabItem() {
            switch (SymType) {
                case IntType:
                    delete data.i;
                    break;
                case DwordType:
                    delete data.dw;
                    break;
                case DoubleType:
                    delete data.d;
                    break;
                case FloatType:
                    delete data.f;
                    break;
                case StringType:
                    delete data.s;
                    break;
                case RectType:
                    delete data.r;
                    break;
                case PointType:
                    delete data.point;
                    break;
                case VectorType:
                    delete data.v;
                    break;
                case RangeType:
                    delete data.range;
                    break;
            }
        }

        union {
            int* i;
            DWORD* dw;
            double* d;
            float* f;
            CString* s;
            CRect* r;
            CPoint* point;
            CAVector* v;
            CARange* range;
        } data;
    };

public:
    CButeMgr();
    RVA(0x000213c0, 0x14c)
    ~CButeMgr() {};

    void Init();
    void Init(void (*pF)(const char* szMsg));

    DWORD GetChecksum() {
        return m_checksum;
    }

    bool Parse(CRezItm* pItem, const char* cryptKey);
    bool Parse(CString sAttributeFilename, int decryptCode = 0);

    bool Save();

    int GetInt(const char* szTagName, const char* szAttName, int defVal);
    int GetInt(const char* szTagName, const char* szAttName);
    void SetInt(const char* szTagName, const char* szAttName, int val);

    DWORD GetDword(const char* szTagName, const char* szAttName, DWORD defVal);
    DWORD GetDword(const char* szTagName, const char* szAttName);
    void SetDword(const char* szTagName, const char* szAttName, DWORD val);

    float GetFloat(const char* szTagName, const char* szAttName, float defVal);
    float GetFloat(const char* szTagName, const char* szAttName);
    void SetFloat(const char* szTagName, const char* szAttName, float val);

    double GetDouble(const char* szTagName, const char* szAttName, double defVal);
    double GetDouble(const char* szTagName, const char* szAttName);
    void SetDouble(const char* szTagName, const char* szAttName, double val);

    CString& GetString(const char* szTagName, const char* szAttName, CString& defVal);
    CString& GetString(const char* szTagName, const char* szAttName);
    void SetString(const char* szTagName, const char* szAttName, const CString& val);

    CRect& GetRect(const char* szTagName, const char* szAttName, CRect& defVal);
    CRect& GetRect(const char* szTagName, const char* szAttName);
    void SetRect(const char* szTagName, const char* szAttName, const CRect& val);

    CPoint& GetPoint(const char* szTagName, const char* szAttName, CPoint& defVal);
    CPoint& GetPoint(const char* szTagName, const char* szAttName);
    void SetPoint(const char* szTagName, const char* szAttName, const CPoint& val);

    CAVector& GetVector(const char* szTagName, const char* szAttName, CAVector& defVal);
    CAVector& GetVector(const char* szTagName, const char* szAttName);
    void SetVector(const char* szTagName, const char* szAttName, const CAVector& val);

    CARange& GetRange(const char* szTagName, const char* szAttName, CARange& defVal);
    CARange& GetRange(const char* szTagName, const char* szAttName);
    void SetRange(const char* szTagName, const char* szAttName, const CARange& val);

    bool Exist(const char* szTagName, const char* szAttName = NULL);

private:
    void Reset();

    void DisplayMessage(const char* szMsg, ...);

    // Parser stuff
    bool Statement();
    bool StatementList();
    bool Tag();
    bool TagList();

    // Scanner stuff
    bool Match(int tok);
    void ConsumeChar();
    short CharClass(unsigned char currentChar);
    short Action(short State, unsigned char currentChar);
    short NextState(short State, unsigned char currentChar);
    void LookupCodes(short State, unsigned char currentChar);
    bool ScanTok();

    DWORD m_decryptCode;
    DWORD m_checksum;
    int m_lineNumber;
    bool m_bLineCounterFlag;

    bool m_bErrorFlag;
    CString m_sErrorString;

    void (*m_pDisplayFunc)(const char* szMsg);

    typedef zSymTab<CSymTabItem> TableOfItems;
    typedef zSymTab<TableOfItems> TableOfTags;

    TableOfTags m_tagTab;

    TableOfItems* m_pCurrTabOfItems;

    TableOfTags m_auxTagTab;
    TableOfTags m_newTagTab;

    static void AuxTabItemsSave(const char* sz, CSymTabItem* pItem, void* p);
    static void NewTabsSave(const char* sz, TableOfItems* pTabOfItems, void* p);

    istream* m_pData;
    iostream* m_pSaveData;

    unsigned char m_currentChar;
    short m_token;
    short m_tokenMinor;

    char m_szTokenString[80];

    CString m_sTagName;
    CString m_sAttribute;

    CString m_sAttributeFilename;

    bool m_bPutChar;
    bool m_bSaving;

    bool m_bCrypt;
    CCryptMgr m_cryptMgr;
};

inline bool CButeMgr::Parse(CRezItm* pItem, const char* cryptKey) {
    if (!pItem) {
        return false;
    }
    m_bCrypt = true;
    char* buf1 = static_cast<char*>(static_cast<void*>(pItem->Load()));
    int len = pItem->GetSize();
    istrstream* pIss = new istrstream(buf1, len);

    m_cryptMgr.SetKey(cryptKey);
    char* buf2 = new char[len];
    ostrstream* pOss = new ostrstream(buf2, len);
    m_cryptMgr.Decrypt(*pIss, *pOss);

    m_pData = new istrstream(buf2, pOss->pcount());

    delete pIss;
    delete pOss;
    pItem->UnLoad();

    Reset();

    m_tagTab.clear();
    m_auxTagTab.clear();
    m_newTagTab.clear();

    bool retVal = true;
    if (!TagList()) {
        m_bErrorFlag = true;
        retVal = false;
    }
    delete m_pData;
    delete buf2;
    return retVal;
}

RVA(0x0003cc20, 0x14e)
inline bool CButeMgr::Parse(CString sAttributeFilename, int decryptCode) {
    ifstream* pIs = new ifstream(sAttributeFilename, ios::in | ios::nocreate);
    m_pData = pIs;
    if (pIs->fail()) {
        return false;
    }
    Reset();
    m_decryptCode = decryptCode;
    m_sAttributeFilename = sAttributeFilename;

    m_tagTab.clear();
    m_auxTagTab.clear();
    m_newTagTab.clear();

    bool retVal = true;
    if (!TagList()) {
        m_bErrorFlag = true;
        retVal = false;
    }

    static_cast<ifstream*>(m_pData)->close();
    delete static_cast<ifstream*>(m_pData);
    return retVal;
}

extern CButeMgr g_ButeMgr;

#endif
