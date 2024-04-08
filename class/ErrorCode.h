#ifndef HOME_ROY_PUBLIC_DITER_CLASS_ERRORCODE_H
#define HOME_ROY_PUBLIC_DITER_CLASS_ERRORCODE_H

//keep in sync with userAuditTrail::errorCode in the DB
enum class ErrorCode {
	invalidState        = 0, //default value, means a logic error as we are reading a default initialized object
	ok                  = 1, //everything is ok
	ipMismatch          = 2, //in case someone change ip during the check is enabled (can be disabled in config)
	userIdDoesNotExists = 3, //in case someone read from the DB and the user has been deleted
	invalidEmail        = 4,
	invalidPassword     = 5,
	emailAlreadyExists  = 6,
	invalidSession      = 7, //in case the session is not valid
	privilegeError      = 8, //in case the user is not allowed to do something
	alreadyExistent     = 9, //in case the user is trying to create something that already exists
};

#endif // HOME_ROY_PUBLIC_DITER_CLASS_ERRORCODE_H
