#pragma once

#include <Arduino.h>
#include <mutex>

#include "config.h"

/*
 * Everything the firmware logs goes through Log rather than Serial. It passes
 * each line straight on to the output (USB serial) and also keeps the most
 * recent LOG_LINE_COUNT lines in memory, so they can be read back later,
 * e.g. by a web page.
 *
 * Each line starts with the local time once NTP has set the clock, or with
 * the uptime (+hh:mm:ss) before that.
 *
 * The main loop and the web task can both log. They run on different cores, so
 * each core builds up its own line and only finished lines are shared.
 */

class Logger : public Print
{
public:
    void init(Print& out);

    size_t write(uint8_t c) override;
    size_t write(const uint8_t* buffer, size_t size) override;

    // Lines are numbered from 0 since boot. False if that line has already
    // been overwritten, or hasn't been logged yet.
    bool     copyLine(uint32_t number, char (&out)[LOG_LINE_LENGTH]) const;
    uint32_t totalLines() const;

private:
    struct PartialLine
    {
        char   text[LOG_LINE_LENGTH] = {};
        size_t length  = 0;
        bool   atStart = true;
    };

    void put(PartialLine& line, char c);
    void writeTimestamp(PartialLine& line);
    void commitLine(PartialLine& line, bool endOfLine);

    Print* m_out = nullptr;

    PartialLine m_partial[portNUM_PROCESSORS];

    // Guards the output and the finished lines below
    mutable std::mutex m_mutex;

    char     m_lines[LOG_LINE_COUNT][LOG_LINE_LENGTH] = {};
    uint32_t m_totalLines = 0;
};

extern Logger Log;
