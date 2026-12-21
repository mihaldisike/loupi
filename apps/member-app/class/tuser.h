#ifndef HOME_ROY_PUBLIC_DITER_CLASS_DITERUSER_H
#define HOME_ROY_PUBLIC_DITER_CLASS_DITERUSER_H

#include "class/ErrorCode.h"
#include "rbk/BoostJson/fwd.h"
#include "rbk/caching/cachable.h"
#include "rbk/mapExtensor/vectorV2.h"
#include "rbk/misc/intTypes.h"
#include "rbk/string/stringoso.h"
#include "stripe.h"

class SqlComposer;
class sqlRow;
class SqlRowV2;
class TUser;
using DiterUserPtr = std::shared_ptr<TUser>;

enum class Action : u32 {
	manageStaff = 1,
	manageUser  = 2,
};

class TUser : public Cachable {
      public:
	enum class Duty : u32 {
		invalid  = 0,
		sudosu   = 1,
		sudo     = 2,
		sOrange  = 3,
		sRed     = 4,
		sGreen   = 5,
		sYellow  = 6,
		consumer = 7,
		NA       = 999,
	};

	enum class Type : u32 {
		invalid   = 0,
		Private   = 1,
		Freelance = 2,
		Business  = 3,
		Manager   = 4,
		NA        = 999,
	};

	[[nodiscard]] bool can(Action action) const;
	[[nodiscard]] bool isA(std::vector<Duty> _duties) const;
	[[nodiscard]] bool isA(Duty _duty) const;
	//For the moment we ASSUME the order of the duties is the same as the hierarchy
	[[nodiscard]] bool isAtLeast(Duty _duty) const;

	//For isAType
	[[nodiscard]] bool isA(Type _type) const;
	bool               isManager();

	[[nodiscard]]

	static vectorV2<TUser> getAdminAndManager();

	[[nodiscard]] bool isLogged() const;

	QByteArray serialize() override;
	void       deserialize(const QByteArray& in) override;

	[[nodiscard]] static DiterUserPtr createFromId(u64 id);
	ErrorCode                         loadFromId(u64 id_);
	ErrorCode                         fromEmail(const QStringAdt& email);
	[[nodiscard]] static DiterUserPtr fromSession(const std::string& sessionId);
	ErrorCode                         login(const QString& _email, const QString& password);
	std::string                       registerSession();
	void                              logout();

	ErrorCode fromJson(const boost::json::object& json);

	TUser& createUser(TUser& tU, const QString& password) const;

	void userRegistration(const QString& password);
	bool changePassword(const QString& password);
	void deleteUser();

	u64              getId() const;
	ErrorCode        getErrorCode() const;
	std::string_view getErrorString() const;
	QString          getErrorString(QString) const;
	std::string      getName() const;
	std::string      getSurname() const;
	std::string      getFullName() const;
	std::string      getCountry() const; // ISO code chosen at sign-up; locked (CountryLock)

	void setIP(const std::string& newIP);
	void setUA(const std::string& newUA);
	void setErrorCode(ErrorCode newErrorCode);

	std::string getIP() const;
	std::string getUA() const;

	void auditTrail(const std::string& action, ErrorCode error) const;

	//TODO perché uso un vettore ?
	const vectorV2<u64>& getAllowedContainers();

	QString getEmail() const;

	[[nodiscard]] Duty getDuty() const;
	[[nodiscard]] Type getType() const;
	[[nodiscard]] bool isSudosu() const;

	[[nodiscard]] bool isEnabled() const;
	[[nodiscard]] bool isPending() const;
	[[nodiscard]] bool isSuspended() const;
	[[nodiscard]] bool isVerifiedEmail() const;
	[[nodiscard]] bool isVerifiedPhone() const;
	[[nodiscard]] bool isSubscriptionActive() const;
	[[nodiscard]] bool isEnabled2Fa() const;

	QString genEmailVerifyCode() const;
	bool    verifyEmail(const QString& code);
	void    setMailVerified();
	void    set2FAEnabled();
	void    setStripeCustomerId(std::string_view stripeCustomerId_);
	void    setStripeSubscriptionStatus(StripeSubscription::Status status_);

	/**
	 * This will check if the user can access and use the platform
	 * mail ok
	 * 2Fa ok
	 * subscription active
	 * */
	[[nodiscard]] bool usageOk(bool redirect = true) const;

	void setLogged(bool newLogged = true);

	std::string getStripeCustomerId();
	std::string storedCustomerId() const;
	std::string storedSubscriptionId() const;

    void setSubscriptionValidUntil(const i64 &newSubscriptionValidUntil);
	void setStripeSubscriptionId(std::string_view stripeSubscriptionId_);

	struct GeoInfo {
		u32         geoname_cid;
		std::string country;
		std::string region;
		std::string city;
        bool set = false;
	};
	[[nodiscard]] GeoInfo             getGeoInfo(bool primary) const;
	[[nodiscard]] boost::json::object getGeoInfoJs(bool primary) const;

	void        fromRow(const SqlRowV2& row);
	SqlComposer toRow(const QString* password = nullptr) const;

	static bool exists(const QString& email);

	u64 getSubscriptionValidUntil() const;

	std::string getStripeSubscriptionId();

      protected:
	QString email;
	Duty    duty = Duty::NA;
	Type    type = Type::NA;
	enum class Status {
		enabled,
		pending,
		suspended,
		NA
	} status = Status::NA;
	friend class TestUser;

      private:
	vectorV2<u64> allowedContainers;
	bool          logged = false;

	u64                        id                       = 0;
	u32                        geoname_cid              = 0;
	u32                        geoname_cid_temporary    = 0;
    i64                        subscriptionValidUntil   = 0;
	//u32                        stripeNextInvoice        = 0;
	StripeSubscription::Status stripeSubscriptionStatus = StripeSubscription::Status::NA;
	std::string                phone;
	std::string                country;
	std::string                name;
	std::string                surname;
	std::string                stripeCustomerId;
	std::string                stripeSubscriptionId;
	std::string                IP;
	std::string                UA;
	bool                       is_verified_email = false;
	bool                       is_verified_phone = false;
	bool                       is_verified_OTP   = false;

	//only loaded on demand
	QString notes;

	/**
	Loaded just for a moment during the login stage or if needed, they are NOT stored during normal execution
	        std::string hashed;
	*/
	//double check done by the server but need JS cooperation on the client side (as is stored into the session storage)
	std::string sessionToken;
	//this is the user cookie
	std::string sessionId;

	ErrorCode errorCode = ErrorCode::invalidState;

	static QByteArray crypt1(const QString& email, const QString& password, const std::string& salt);
	static QByteArray crypt2(const QString& email, const QString& password);
	bool              verifyPassword(const QString& email, const QString& password, const QByteArray& hashed) const;
};

class QStringAdt;
class DiterAdmin : public TUser {
      public:
	void initialAdminSetup(const QStringAdt& _email, const QString& password);
};

#endif // HOME_ROY_PUBLIC_DITER_CLASS_DITERUSER_H
