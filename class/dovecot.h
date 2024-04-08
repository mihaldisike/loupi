#ifndef HOME_ROY_PUBLIC_DITER_CLASS_DOVECOT_H
#define HOME_ROY_PUBLIC_DITER_CLASS_DOVECOT_H
#include <QString>

class Log;

class Dovecot {
      public:
	Dovecot();
	static bool              removeDomain(const QString& domain);
	static Log               addDomain(const QString& domain);
	[[nodiscard]] static Log reload();
};

#endif // HOME_ROY_PUBLIC_DITER_CLASS_DOVECOT_H
