#pragma once

#include <string>
#include <unordered_map>

namespace JsonUtil {

std::wstring Utf8ToWide(const std::string& utf8);
std::string WideToUtf8(const std::wstring& wide);

// Escapes a UTF-8 string into a JSON string literal (including surrounding quotes).
std::string Quote(const std::string& value);

// Parses a flat JSON object containing string/bool/number values into key -> string pairs.
bool ParseFlatObject(const std::string& json, std::unordered_map<std::string, std::string>& outFields);

// Convenience lookup helper.
std::string GetString(const std::unordered_map<std::string, std::string>& fields, const std::string& key);

} // namespace JsonUtil
