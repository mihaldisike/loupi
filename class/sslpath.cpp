#include "sslpath.h"
#include "config.h"
#include "rbk/RAII/resetAfterUse.h"
#include "rbk/fmtExtra/includeMe.h"
#include <QFile>

//Qt ssl is not working for *REASON*

#include <QSslSocket>

SslPath::SslPath(const StringAdt& _site2listen) {
	set(_site2listen);
}

void SslPath::set(const StringAdt& _site2listen) {
	//TODO add a check that this is a naked FQDN without http and stuff
	site2listen = _site2listen;
	folder      = conf().path.acmeCertPath / F("{}_ecc/", _site2listen);

	fullchain = folder / "fullchain.cer";
	key       = folder / F("{}.key", _site2listen);
	cert      = folder / F("{}.cer", _site2listen);

	files.push_back(fullchain);
	files.push_back(key);
	files.push_back(cert);
}

QString SslPath::checkExists() {
	for (auto& file : files) {
		if (!std::filesystem::exists(file)) {
			return F16(file.string() + " does not exists");
		}
	}

	exists = true;
	return {};
}

QStringAdt SslPath::existsAndValid(bool alsoWWW, bool plain) {

	auto res = checkExists();
	if (!exists) {
		echo ("file not exists " + res);
		return res;
	}

	//we check the SAN just for some
	if (!(checkSAN(fullchain, alsoWWW, plain) &&
	      checkSAN(cert, alsoWWW, plain))) {
		return lastError;
	}

	for (auto& file : files) {
		QStringAdt fn = file;

		QFile fp(fn);
		if (!fp.open(QIODevice::ReadOnly)) {
			return "Unable to open " + fn;
		}
		QSslCertificate certificate(&fp, QSsl::Pem);

		{
			QDateTime expirationDate = certificate.expiryDate();
			auto      delta          = QDateTime::currentDateTime().daysTo(expirationDate);
			if (delta < 0) {
				return F16(fn + " is expired");
			}
			if (delta < 7) {
				soonToExpire = true;
			}
		}
		valid = true;
	}
	return "";
}

void SslPath::deleteFolder() {
	std::error_code ec;
	std::filesystem::remove(folder, ec);
}

bool SslPath::checkSAN(const QStringAdt& fn, bool alsoWWW, bool plain) {
	QFile fp(fn);

	if (!fp.open(QIODevice::ReadOnly)) {
		lastError = "Unable to open " + fn;
		return false;
	}

	QSslCertificate certificate(&fp, QSsl::Pem);
	//not all certificate contain the subjectAlternativeNames
	auto names = certificate.subjectAlternativeNames().values(QSsl::AlternativeNameEntryType::DnsEntry);
	if (plain) {
		if (!names.contains(site2listen)) {
			lastError = F16(fn + " does not contains " + site2listen);
			return false;
		}
	}

	if (alsoWWW) {
		if (!names.contains("www." + site2listen)) {
			lastError = F16(fn + " does not contains www." + site2listen);
			return false;
		}
	}
	//we can not care less if the cert contains more SAN than needed
	return true;
}
