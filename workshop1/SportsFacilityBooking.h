// SportsFacilityBooking.h
// Sports Facility Booking System - terminal UI only (Workshop 1, BAXU 2913)
// Class declaration. The member functions are defined in SportsFacilityBooking.cpp
#ifndef SPORTSFACILITYBOOKING_H
#define SPORTSFACILITYBOOKING_H

#include <string>
#include <vector>

// ---------------------------------------------------------------- data records
// Fixed demo data is used for the screens. There is no database; nothing is saved.
struct UserRec {
    int id;
    std::string name, email, phone, type, idNo, status;
};

struct FacilityTypeRec {
    int id;
    std::string name;
};

struct FacilityRec {
    int id;
    int typeId;
    std::string name, location;
    int capacity;
    double rate;            // RM per hour
    std::string status;     // Available, Maintenance, Closed
};

struct SlotRec {
    int id;
    std::string start, end;
};

struct BookingRec {
    int id;
    int facilityId;
    std::string date;           // DD/MM/YYYY
    std::vector<int> slots;     // slot ids
    std::string ownerId;        // USER.IdentityNo of the user who booked
    double total;
    std::string status;         // Confirmed, Cancelled, Completed
    bool hasDamage;
};

// ---------------------------------------------------------------- who is signed in
struct Session {
    bool signedIn;
    std::string name;
    std::string userType;   // Student, Staff or Admin
    std::string idNumber;   // matric / staff number (USER.IdentityNo)

    Session() : signedIn(false) {}
    bool isAdmin() const { return signedIn && userType == "Admin"; }
    void clear() { signedIn = false; name.clear(); userType.clear(); idNumber.clear(); }
};

// ---------------------------------------------------------------- the system
class SportsFacilityBooking {
public:
    void run();                    // sign in -> home screen -> log out -> sign in ...

private:
    // Authentication and home screen
    bool signIn();
    bool logOut();
    void homeScreen();

    // Module 1 - User Management (Admin only)
    void runUserManagement();
    void addUser();
    void viewUsers();
    void updateUser();
    void deleteUser();
    void searchUsers();

    // Module 2 - Facility Management
    void runFacilityManagement();
    void addFacility();
    void viewFacilities();
    void updateFacility();
    void deleteFacility();
    void searchFacilities();
    void recordDamage();
    void markRepaired();

    // Module 3 - Booking Management
    void runBookingManagement();
    void makeBooking();
    void viewBookings();
    void updateBooking();
    void cancelBooking();
    void searchBookings();
    void checkAvailability();
    void preventDoubleBooking();
    void calculateFee();
    void recordLateUse();

    // Module 4 - Reporting (Admin only)
    void runReporting();
    void bookingReport();
    void usageReport();
    void feeReport();
    void damageReport();
};

#endif
