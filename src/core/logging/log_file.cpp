#include "rend/core/logging/log_file.h"

#include <utility>

using namespace rend::core::logging;

LogFile::LogFile(std::string filepath)
    :
        _filepath(std::move(filepath))
{
    _stream.open(_filepath, std::ios::out | std::ios::trunc);
}

LogFile::~LogFile(void)
{
    _stream.flush();
    _stream.close();
}

const std::string& LogFile::get_filepath(void) const
{
    return _filepath;
}

void LogFile::write(const std::string& output)
{
    _stream << output << "\n";
    _stream.flush();
}
