// UarmsException.h - exception types used by the Person C module (Results & Fees).
#pragma once
#include <stdexcept>
#include <string>

/** Base class of every error this module throws deliberately. */
class UarmsException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/** Thrown when user input breaks a rule (score out of range, overpayment, empty field...). */
class ValidationException : public UarmsException {
public:
    using UarmsException::UarmsException;
};

/** Thrown when the logged-in user's role is not allowed to do the action. */
class AuthorizationException : public UarmsException {
public:
    using UarmsException::UarmsException;
};

/** Thrown when a requested record does not exist. */
class NotFoundException : public UarmsException {
public:
    using UarmsException::UarmsException;
};

/** Thrown by an IDatabase implementation when MySQL reports an error (e.g. a foreign key blocks a delete). */
class DatabaseException : public UarmsException {
public:
    using UarmsException::UarmsException;
};
