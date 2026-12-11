#pragma once

#include <string.h>
#include "ServerFramework/ServerBody.h"

// Certification records retain the original x86 wire format on every architecture.
// Pointer slots on the wire are reserved; local links are rebuilt after decoding.
template <class T>
struct CertRecordCodec
{
    enum { WIRE_SIZE = sizeof(T) };
    static void Encode(BYTE* bytes, const T& record) { memcpy(bytes, &record, WIRE_SIZE); }
    static void Decode(T& record, const BYTE* bytes) { memcpy(&record, bytes, WIRE_SIZE); }
};

template <>
struct CertRecordCodec<CERT_FARM_CONTENT>
{
    enum { WIRE_SIZE = 6 };
    static void Encode(BYTE* bytes, const CERT_FARM_CONTENT& record)
    {
        memset(bytes, 0, WIRE_SIZE);
        memcpy(bytes, &record, 2);
    }
    static void Decode(CERT_FARM_CONTENT& record, const BYTE* bytes)
    {
        memcpy(&record, bytes, 2);
        record.pFarm = NULL;
    }
};

template <>
struct CertRecordCodec<CERT_SHARD>
{
    enum { WIRE_SIZE = 559 };
    static void Encode(BYTE* bytes, const CERT_SHARD& record)
    {
        memset(bytes, 0, WIRE_SIZE);
        memcpy(bytes, &record, 552);
        bytes[556] = record.b556;
        memcpy(bytes + 557, &record.w557, sizeof(WORD));
    }
    static void Decode(CERT_SHARD& record, const BYTE* bytes)
    {
        memcpy(&record, bytes, 552);
        record.pFarm = NULL;
        record.b556 = bytes[556];
        memcpy(&record.w557, bytes + 557, sizeof(WORD));
    }
};

template <>
struct CertRecordCodec<SERVER_BODY>
{
    enum { WIRE_SIZE = 40 };
    static void Encode(BYTE* bytes, const SERVER_BODY& record)
    {
        memset(bytes, 0, WIRE_SIZE);
        memcpy(bytes, &record, 20);
    }
    static void Decode(SERVER_BODY& record, const BYTE* bytes)
    {
        memcpy(&record, bytes, 20);
        record.pModule = NULL;
        record.pMachine = NULL;
        record.pDivision = NULL;
        record.pFarm = NULL;
        record.pShard = NULL;
    }
};

template <class TStream, class T>
void ReadCertRecord(TStream* stream, T& record)
{
    BYTE bytes[CertRecordCodec<T>::WIRE_SIZE];
    stream->Read(bytes, sizeof(bytes));
    CertRecordCodec<T>::Decode(record, bytes);
}

template <class TStream, class T>
void WriteCertRecord(TStream* stream, const T& record)
{
    BYTE bytes[CertRecordCodec<T>::WIRE_SIZE];
    CertRecordCodec<T>::Encode(bytes, record);
    stream->Write(bytes, sizeof(bytes));
}
