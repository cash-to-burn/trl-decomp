#pragma once

#ifndef CDC_FILESYSTEM_H
#define CDC_FILESYSTEM_H

#include "common.h"

namespace cdc {

class FileSystem {
public:
    virtual ~FileSystem() {}

    virtual bool FileExists(const char *path) = 0;
    virtual uint32_t GetFileSize(const char *path) = 0;
    virtual void *OpenFile(const char *path) = 0;
    virtual void Release() = 0;
    virtual int Poll() { return 0; }
    virtual void ProcessRequests() {}
};

// PDB TI: 0x6077 / size: 0x04
class FileRequest {
public:
    virtual ~FileRequest() {}
    virtual int AddRef() { return 0; }
    virtual int Release() { return 0; }
    virtual void SetSize(unsigned int) {}
    virtual void SetCompressedSize(unsigned int) {}
    virtual void Cancel() {}
};
static_assert(sizeof(FileRequest) == 0x04, "cdc::FileRequest size mismatch");

// PDB TI: 0x60ff / size: 0x04
class FileReceiver {
public:
    virtual unsigned int ReceiveData(const char* data, unsigned int dataSize, unsigned int offset) = 0; // +0x00
    virtual void ReceiveStarted(FileRequest* request, unsigned int size) { (void)request; (void)size; }  // +0x04
    virtual void ReceiveCancelled(FileRequest* request) { (void)request; }                              // +0x08
    virtual void ReceiveDone(FileRequest* request) { (void)request; }                                   // +0x0c
    virtual ~FileReceiver() {}
};
static_assert(sizeof(FileReceiver) == 0x04, "cdc::FileReceiver size mismatch");

} // namespace cdc

#endif // CDC_FILESYSTEM_H
