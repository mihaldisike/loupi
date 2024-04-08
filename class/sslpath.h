#ifndef HOME_ROY_PUBLIC_DITER_CLASS_SSLPATH_H
#define HOME_ROY_PUBLIC_DITER_CLASS_SSLPATH_H

#include "rbk/string/stringoso.h"
#include <QString>
#include <filesystem>

class QSslCertificate;
struct SslPath {
	/*
Your cert is in: /root/.acme.sh/mua.digital-comm.it_ecc/mua.digital-comm.it.cer
Your cert key is in: /root/.acme.sh/mua.digital-comm.it_ecc/mua.digital-comm.it.key
The intermediate CA cert is in: /root/.acme.sh/mua.digital-comm.it_ecc/ca.cer
And the full chain certs is there: /root/.acme.sh/mua.digital-comm.it_ecc/fullchain.cer
*/

	std::filesystem::path folder;

	std::filesystem::path key;
	std::filesystem::path fullchain;

	std::vector<std::filesystem::path> files;

	SslPath() = default;
	SslPath(const StringAdt& _site2listen);
	void       set(const StringAdt& _site2listen);
	QString    checkExists();
	QStringAdt existsAndValid(bool alsoWWW, bool plain);
	void       deleteFolder();

	//7 days or less
	QStringAdt site2listen;
	QString    lastError;
	bool       soonToExpire = false;
	bool       exists       = false;
	bool       valid        = false;

	bool checkSAN(const QStringAdt& fn, bool alsoWWW, bool plain);

      private:
	//Do not use CERT!!! use fullchain
	std::filesystem::path cert;
};

#endif // HOME_ROY_PUBLIC_DITER_CLASS_SSLPATH_H
