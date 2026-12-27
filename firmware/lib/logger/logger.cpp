#include <Arduino.h>
#include <time.h>

#include "logger.h"

Logger Log;

// Before NTP has run the clock counts up from 1970, so anything earlier than
// this means "not set yet"
static constexpr time_t CLOCK_VALID_AFTER = 1700000000;

void Logger::init(Print& out)
{
    m_out = &out;
}

size_t Logger::write(uint8_t c)
{
    return write(&c, 1);
}

size_t Logger::write(const uint8_t* buffer, size_t size)
{
    PartialLine& line = m_partial[xPortGetCoreID()];

    for (size_t i = 0; i < size; i++)
    {
        char c = (char)buffer[i];

        // Stamp a line when its first character arrives; blank lines stay blank
        if (line.atStart && c != '\r' && c != '\n')
        {
            line.atStart = false;
            writeTimestamp(line);
        }

        put(line, c);
    }

    return size;
}

bool Logger::copyLine(uint32_t number, char (&out)[LOG_LINE_LENGTH]) const
{
    std::lock_guard<std::mutex> lock(m_mutex);

    if (number >= m_totalLines || m_totalLines - number > LOG_LINE_COUNT)
    {
        return false;
    }

    memcpy(out, m_lines[number % LOG_LINE_COUNT], LOG_LINE_LENGTH);
    return true;
}

uint32_t Logger::totalLines() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_totalLines;
}

void Logger::put(PartialLine& line, char c)
{
    if (c == '\r')
    {
        return;
    }

    if (c == '\n')
    {
        commitLine(line, true);
        line.atStart = true;
        return;
    }

    line.text[line.length++] = c;

    // Leave room for the terminator; an overlong line just wraps.
    if (line.length == LOG_LINE_LENGTH - 1)
    {
        commitLine(line, false);
    }
}

void Logger::writeTimestamp(PartialLine& line)
{
    char text[16];
    time_t now = time(nullptr);

    if (now > CLOCK_VALID_AFTER)
    {
        struct tm timeinfo {};
        localtime_r(&now, &timeinfo);
        strftime(text, sizeof(text), "<%H:%M:%S> ", &timeinfo);
    }
    else
    {
        unsigned long seconds = millis() / 1000;
        snprintf(text, sizeof(text), "<+%02lu:%02lu:%02lu> ",
            seconds / 3600, seconds / 60 % 60, seconds % 60);
    }

    for (const char* p = text; *p != '\0'; p++)
    {
        put(line, *p);
    }
}

void Logger::commitLine(PartialLine& line, bool endOfLine)
{
    line.text[line.length] = '\0';

    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_out != nullptr)
    {
        m_out->write((const uint8_t*)line.text, line.length);
        if (endOfLine)
        {
            m_out->println();
        }
    }

    memcpy(m_lines[m_totalLines % LOG_LINE_COUNT], line.text, line.length + 1);
    m_totalLines++;

    line.length = 0;
}
