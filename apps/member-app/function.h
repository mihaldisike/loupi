#ifndef HOME_ROY_PUBLIC_DITER_FUNCTION_H
#define HOME_ROY_PUBLIC_DITER_FUNCTION_H

#include "rbk/log/log.h"
#include "rbk/number/intTypes.h"
#include "rbk/string/stringoso.h"
#include <QString>
#include <map>
#include <qcontainerfwd.h>
#include <boost/json/fwd.hpp>
#include <string>

std::string defaultHeader();
std::string assetVersion();
void        checkInitialUserExists();
void        checkInitialSetup();

void cacheWrite(const QStringAdt& key, const QByteAdt& value, u64 expireAt);
void cacheWriteFiveMinutes(const QStringAdt& key, const QByteAdt& value);
void cacheWriteHour(const QStringAdt& key, const QByteAdt& value);

#include <chrono>
std::optional<QByteArray> cacheRead(const QStringAdt& key, std::chrono::seconds maxAge);

std::optional<QByteArray> cacheRead(const QStringAdt& key, u64 maxAge);
std::optional<QByteArray> cacheReadFiveMinutes(const QStringAdt& key);
std::optional<QByteArray> cacheReadForever(const QStringAdt& key);

void maintainance();
void preInit();

void checkDbSchema();

void veryifyDBState();

// Scalar JSON value as text: strings as-is, integers formatted, anything else empty.
std::string jsonText(const boost::json::value* value);
// 100000 -> "100,000"; negatives clamp to 0.
std::string thousands(i64 value);
// A date as members see it, e.g. "21 Dec 2026".
std::string day(i64 unixTime);
boost::json::object userData();
#endif // HOME_ROY_PUBLIC_DITER_FUNCTION_H
