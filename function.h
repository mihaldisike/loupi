#ifndef HOME_ROY_PUBLIC_DITER_FUNCTION_H
#define HOME_ROY_PUBLIC_DITER_FUNCTION_H

#include "rbk/log/log.h"
#include "rbk/number/intTypes.h"
#include "rbk/string/stringoso.h"
#include <QString>
#include <map>
#include <qcontainerfwd.h>
#include <string>

std::string defaultHeader();
void        checkInitialUserExists();
void        checkInitialSetup();
void        checkRoundCubeIsInstalled();
QByteArray  getLastContainerFingerprintInternet();
struct ContainerFingerprint {
	QString fingerprint;
	Log     log;
};
ContainerFingerprint prepareContainerFingerprintImage();

Log reloadNginx();

//Section - Key - Value
using IniMap = std::map<QString, std::map<QString, QString>>;
void iniWriter(const QStringAdt& path, const IniMap& pack);

QByteArray poorManIni(const std::map<QString, QString>& param);

void cacheWrite(const QStringAdt& key, const QByteAdt& value, u64 expireAt);
void cacheWriteFiveMinutes(const QStringAdt& key, const QByteAdt& value);
void cacheWriteHour(const QStringAdt& key, const QByteAdt& value);

#include <chrono>
std::optional<QByteArray> cacheRead(const QStringAdt& key, std::chrono::seconds maxAge);

std::optional<QByteArray> cacheRead(const QStringAdt& key, u64 maxAge);
std::optional<QByteArray> cacheReadFiveMinutes(const QStringAdt& key);
std::optional<QByteArray> cacheReadForever(const QStringAdt& key);

class Container;
QByteArray checkPostfixStartOk(const Container* container = nullptr);

boost::json::object checkPostfixReport(const Container* container = nullptr);

bool isSmtpProxyConfigured();

void maintainance();
void preInit();

__uid_t getWwwRunId();

void checkDbSchema();

void veryifyDBState();
#endif // HOME_ROY_PUBLIC_DITER_FUNCTION_H
