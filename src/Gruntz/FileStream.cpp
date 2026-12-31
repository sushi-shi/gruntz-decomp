#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/FileStream.h>

#include <Gruntz/Multi.h>

RVA(0x000bd3e0, 0x34)
void CFileLog::OpenLogFile(char* path) {
    g_gruntzLogFile.Open(path, CFile::modeCreate, NULL);
    g_gruntzLogFile.Close();
    g_gruntzLogFile.Open(path, CFile::modeWrite, NULL);
}

RVA(0x000bd430, 0xa)
void CFileLog::CloseLogFile() {
    g_gruntzLogFile.Close();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000bd450, 0x16)
void CFileLog::OpenGruntzLog() {
    CloseLogFile();
    OpenLogFile("c:\\gruntz.log");
}

// @identity-TODO: owner, ABI, and false result are proven; the query identity is not.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000bd480, 0x3)
b32 CFileLog::IsLoggingEnabled() {
    return false;
}

RVA(0x000bd4a0, 0x3)
void CMulti::WriteTag(const char*) {}

// @identity-TODO FileLogNoOp: no caller or operand proves the name or a receiver.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000bd4c0, 0x1)
void FileLogNoOp() {}

// @identity-TODO FileLogNoOpNext: no caller or operand proves the name or a receiver.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000bd4e0, 0x1)
void FileLogNoOpNext() {}
