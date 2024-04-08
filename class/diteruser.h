#ifndef HOME_ROY_PUBLIC_DITER_CLASS_DITERUSER_H
#define HOME_ROY_PUBLIC_DITER_CLASS_DITERUSER_H

#include "class/ErrorCode.h"
#include "rbk/caching/cachable.h"
#include "rbk/mapExtensor/vectorV2.h"
#include "rbk/misc/intTypes.h"
#include "rbk/string/stringoso.h"

class sqlRow;
class DiterUser;
using DiterUserPtr = std::shared_ptr<DiterUser>;

class DiterUser : public Cachable {
      public:
	enum Level {
		NA,
		client,
		manager,
		admin
	} level = NA;

	static vectorV2<DiterUser> getAdminAndManager();
	static vectorV2<DiterUser> getUser4Container(u64 id);

	//here you have to handle the userAuditTrail
	[[nodiscard]] bool canManage(u64 containerId);
	//this one will handle for you
	[[nodiscard]] bool canManage(u64 containerId, const std::string& action);
	[[nodiscard]] bool isLogged() const;
	[[nodiscard]] bool isManager() const;
	[[nodiscard]] bool isAdmin() const;

	QByteArray serialize() override;
	void       deserialize(const QByteArray& in) override;

	[[nodiscard]] static DiterUserPtr createFromId(u64 id);
	ErrorCode                         loadFromId(u64 id_);
	ErrorCode                         fromEmail(const QStringAdt& email);
	[[nodiscard]] static DiterUserPtr fromSession(const std::string& sessionId);
	ErrorCode                         login(const QString& _email, const QString& password);
	std::string                       registerSession();
	void                              logout();

	ErrorCode associateContainer(u64 containerId, DiterUser& user);
	ErrorCode dissociateContainer(u64 containerId, DiterUser& user);

	DiterUser createUser(const QString& _email, const QString& password, Level _level);
	bool      changePassword(const QString& password);
	void      deleteUser();

	u64              getId() const;
	ErrorCode        getErrorCode() const;
	std::string_view getErrorString() const;
	QString          getErrorString(QString) const;
	std::string      getName() const;
	std::string      getCrypt() const;

	void setIP(const std::string& newIP);
	void setUA(const std::string& newUA);
	void setErrorCode(ErrorCode newErrorCode);

	std::string getIP() const;
	std::string getUA() const;

	void auditTrail(const std::string& action, ErrorCode error) const;

	//TODO perché uso un vettore ?
	const vectorV2<u64>& getAllowedContainers();

	QString getEmail() const;

      protected:
	QString email;

      private:
	vectorV2<u64> allowedContainers;
	bool          logged = false;

	u64  id      = 0;
	bool enabled = false;

	std::string IP;
	std::string UA;
	//double check done by the server but need JS cooperation on the client side (as is stored into the session storage)
	std::string sessionToken;
	//this is the user cookie
	std::string sessionId;
	//this is the user password for the htaccess file
	std::string crypt;

	ErrorCode errorCode = ErrorCode::invalidState;

	void fromRow(const sqlRow& row);

	static QByteArray crypt1(const QString& email, const QString& password, const std::string& salt);
	static QByteArray crypt2(const QString& email, const QString& password);
	bool              verifyPassword(const QString& email, const QString& password, const QByteArray& hashed) const;
};

class QStringAdt;
class DiterAdmin : public DiterUser {
      public:
	void initialAdminSetup(const QStringAdt& _email, const QString& password);
	void promoteToAdmin();
};

#endif // HOME_ROY_PUBLIC_DITER_CLASS_DITERUSER_H
