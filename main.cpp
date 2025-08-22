#include <iostream>
#include <iomanip>
#include <regex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <limits>
#include <vector>
#include <conio.h> // For getch() on Windows
#include <chrono>   // For time duration
#include <thread>   // For this_thread::sleep_for

using namespace std;

struct Event {
    string email;
    string eventName;
    string eventDate;
    string eventPlace;
    string eventTime;
    bool isPaid;
    double themePrice; // To store the theme price
    int themeChoice;  // Store the selected theme (1-5)
    double totalAmount;
    int invitationChoice;
    bool isInvitationGenerated = false;

    // Constructor to initialize default values
    Event()
        : eventName(""), eventDate(""), eventPlace(""), eventTime(""),
        isPaid(false), themeChoice(0), themePrice(0.0), totalAmount(0.0), invitationChoice(0) {
    }
};

struct User {
    string name;
    string password;
    bool isMember;
    vector<Event> events; // Vector that stores multiple events
    bool hasEventRegistered; // Flag to track if the user has registered for any event
    bool hasPaid;  // Track payment status 
    double totalAmount; // Store total amount including food package and other services
    string foodChoice;
    string feedback;  // New fields for feedback
    int starRating; // 1 to 5 stars

    // Default constructor to initialize the struct members
    User() : isMember(false), hasEventRegistered(false), hasPaid(false),
        totalAmount(0.0), starRating(0) {
    }

    // Constructor to initialize the struct with passed arguments
    User(string n, string p, bool member)
        : name(n), password(p), isMember(member), hasEventRegistered(false), hasPaid(false),
        totalAmount(0.0), starRating(0) {
    }
};

// Function prototypes
void registerUser();
void loginUser();
void staffLogin();
void eventMenu(const string& email);
void registerEvent(const string& email);  // New function for event registration
bool is_valid_date(const string& date); // Define the missing function
void eventMarketing();
void paymentCheckout(const string& email, Event& event);
void generateReceipt(const string& email, Event& event, double basePrice, double themePrice, double totalAmount);
void processCreditCardPayment(const string& email, double totalAmount, Event& event);
void processEwalletPayment(const string& email, double totalAmount, Event& event);
void processOnlineBankingPayment(const string& email, double totalAmount, Event& event);
void printHeader();
void printDivider();
void printMenu();
void printBoxBorder();
void submitFeedback(const string& email);
void displayStars(int rating);
void printBirthdayArt();
void createAdvertisement(Event& event);
void printInvitation(const User& user);
void staffPrintInvitation();
void monitoringEvent();

// Mock database: email -> User struct
unordered_map<string, User> users;

vector<string> registeredEmails;

// Function to validate email format.
bool isValidEmail(const string& email) {
    const regex emailRegex(R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)");
    return regex_match(email, emailRegex);
}

// Function to read hidden input (for PIN validation)
string hiddenInput(int maxLength) {
    string input;
    char ch;
    int length = 0;

    while (length < maxLength) {
        ch = _getch();  // Windows-specific; use termios for Unix-based systems
        if (ch == 13) {  // Enter key
            if (length == maxLength) {
                break;
            }
            else {
                cout << "\nPlease enter exactly " << maxLength << " digits.\n";
                input.clear();
                length = 0;  // Reset if user doesn't input exactly 6 digits
                continue;
            }
        }
        else if (ch == 8) {  // Backspace key
            if (length > 0) {
                input.pop_back();
                length--;
                cout << "\b \b";  // Remove last character from the console
            }
        }
        else if (isdigit(ch)) {  // Allow only digits
            input.push_back(ch);
            length++;
            cout << '*';  // Display * instead of the actual character
        }
    }

    cout << endl;
    return input;
}

// Function to read hidden bank password input (alphanumeric, no length limit)
string hiddenBankPasswordInput() {
    string input;
    char ch;

    while (true) {
        ch = _getch();  // Windows-specific; use termios for Unix-based systems
        if (ch == 13) {  // Enter key
            break;  // Proceed once the user hits Enter
        }
        else if (ch == 8) {  // Backspace key
            if (!input.empty()) {
                input.pop_back();
                cout << "\b \b";  // Remove last character from the console
            }
        }
        else if (isalnum(ch)) {  // Allow only alphanumeric characters
            input.push_back(ch);
            cout << '*';  // Display * instead of the actual character
        }
    }

    cout << endl;
    return input;
}

// Function to read password securely (hidden input).
string readPassword() {
    string password;
    char ch;

    cout << "Enter your password: ";
    while (true) {
        ch = _getch(); // Use _getch() for hiding input on Windows
        if (ch == '\r') { // Enter key (carriage return)
            break;
        }
        else if (ch == '\b' && !password.empty()) { // Backspace handling
            cout << "\b \b";
            password.pop_back();
        }
        else {
            cout << '*';
            password += ch;
        }
    }
    cout << endl;
    return password;
}

// Function to get the theme name based on themeChoice
string getThemeName(int themeChoice) {
    switch (themeChoice) {
    case 1: return "Winter Wonderland";
    case 2: return "Circus or Carnival";
    case 3: return "Fantasy Adventure";
    case 4: return "Gaming Party";
    case 5: return "Art and Craft Party";
    default: return "Unknown Theme";
    }
}

// Function to log in a user.
void loginUser() {
    string email, password;

    cout << "=== User Login ===\n";

    // Input and validate email.
    do {
        cout << "Enter your email: ";
        cin >> email;

        if (!isValidEmail(email)) {
            cout << "Invalid email format. Please try again.\n";
        }
        else {
            break;
        }
    } while (true);

    // Input hidden password after email validation.
    password = readPassword();

    // Check if the email is registered.
    if (users.find(email) == users.end()) {
        cout << "This email is not registered. Redirecting to registration...\n";
        registerUser();
        return;
    }

    // Password retry loop
    while (users[email].password != password) {
        cout << "Incorrect password. Please try again.\n";
        password = readPassword();  // Allow the user to input the password again
    }

    cout << "Login successful! Welcome back, " << users[email].name << ".\n";
    eventMenu(email); // Show the event menu after successful login
}

string selection, staff_email, staff_password, financial;

// Function for staff login.
void staffLogin() {
    system("cls");
    string email, password;
    const int MAX_RETRIES = 3; // Maximum allowed attempts
    int attempts = 0;

    cout << "=== Staff Login ===\n";

    // Validate staff email.
    while (true) {
        cout << "Enter staff email: ";
        cin >> email;

        if (!isValidEmail(email)) {
            cout << "Invalid email format. Please try again.\n";
        }
        else if (email != "staff@gmail.com") {
            cout << "Unauthorized email. Only staff can access this section.\n";
            return; // Exit the function if email is unauthorized
        }
        else {
            break; // Valid staff email entered
        }
    }

    // Password input with retry mechanism
    while (attempts < MAX_RETRIES) {
        password = readPassword(); // Function to securely read password

        if (password == "staff1234") { // Replace with secure password handling in production
            cout << "Staff login successful. Welcome, Admin.\n";
            break; // Correct password entered
        }
        else {
            attempts++;
            cout << "Incorrect password. Attempts left: " << (MAX_RETRIES - attempts) << "\n";
            if (attempts >= MAX_RETRIES) {
                cout << "Maximum attempts reached. Access denied.\n";
                return; // Exit the function after max attempts
            }
        }
    }

    // Staff menu loop after login
    while (true) {
        cout << "\n================= Staff Menu =================\n";
        cout << "1. View Financial Statement\n";
        cout << "2. Analyze Feedback and Surveys\n";
        cout << "3. Manage Advertisements\n";
        cout << "4. Monitor Registered Events\n";
        cout << "5. Exit Staff System\n";
        cout << "=============================================\n";
        cout << "Please choose your selection (eg 1, 2, 3): ";
        cin >> selection;

        // Option 1: Display all registered users and their events
        if (selection == "1") {
            system("cls");
            cout << "\n=== All Registered Users and Their Events ===\n";

            if (users.empty()) {
                cout << "No users registered yet.\n";
            }
            else {
                int totalEvents = 0;
                double totalRevenue = 0.0;

                // Iterate over all users in the `users` map
                for (const auto& entry : users) {
                    const string& userEmail = entry.first;

                    // Skip staff account
                    if (userEmail == "staff@gmail.com") continue;

                    const User& userObj = entry.second;

                    cout << "--------------------------------------------\n";
                    cout << "User Name : " << userObj.name << "\n";
                    cout << "User Email: " << userEmail << "\n";
                    cout << "Membership: " << (userObj.isMember ? "Yes (Member)" : "No (Non-Member)") << "\n";

                    // Display events registered by the user
                    if (userObj.events.empty()) {
                        cout << "No events registered by this user.\n";
                    }
                    else {
                        cout << "Registered Events:\n";
                        for (size_t i = 0; i < userObj.events.size(); ++i) {
                            const Event& evt = userObj.events[i];
                            cout << "  Event #" << i + 1 << ":\n";
                            cout << "    Name       : " << evt.eventName << "\n";
                            cout << "    Date       : " << evt.eventDate << "\n";
                            cout << "    Place      : " << evt.eventPlace << "\n";
                            cout << "    Time       : " << evt.eventTime << "\n";
                            cout << "    Paid       : " << (evt.isPaid ? "Yes" : "No") << "\n";
                            cout << "    Total Amount Paid: RM " << fixed << setprecision(2) << evt.totalAmount << "\n";

                            // Increment total events and revenue
                            if (evt.isPaid) {
                                totalEvents++;
                                totalRevenue += evt.totalAmount;
                            }
                        }
                    }

                    cout << "Total cost paid from this account: RM "
                        << fixed << setprecision(2) << userObj.totalAmount << "\n";
                }

                // Display overall summary for all accounts
                cout << "\n--------------------------------------------\n";
                cout << "Total number of events: " << totalEvents << "\n";
                cout << "Total revenue from all customers: RM "
                    << fixed << setprecision(2) << totalRevenue << "\n";
                cout << "--------------------------------------------\n";
            }
        }

        // Staff menu option 2: Survey and Feedback Analysis
        else if (selection == "2") {
            system("cls");
            cout << "=== Survey and Feedback Analysis ===\n";

            if (users.empty()) {
                cout << "No users have registered or submitted feedback.\n";
            }
            else {
                for (const auto& entry : users) {
                    const string& userEmail = entry.first;
                    const User& user = entry.second;

                    // Skip staff account
                    if (userEmail == "staff@gmail.com") continue;

                    cout << "----------------------------------------\n";
                    cout << "User Name     : " << user.name << "\n";
                    cout << "Email         : " << userEmail << "\n";
                    cout << "Membership    : " << (user.isMember ? "Yes" : "No") << "\n";
                    cout << "Feedback      : " << (user.feedback.empty() ? "No feedback given" : user.feedback) << "\n";

                    // Display star rating
                    if (user.starRating > 0) {
                        cout << "Star Rating   : ";
                        displayStars(user.starRating); // Call the star display function
                    }
                    else {
                        cout << "Star Rating   : Not rated yet\n";
                    }
                }
            }
            cout << "----------------------------------------\n";
        }

        else if (selection == "3") {
            system("cls");
            cout << "==================== Advertising ====================\n";
            cout << endl;

            if (users.empty()) {
                cout << "\nNo users have registered the event.\n";
            }
            else {
                staffPrintInvitation();
            }
            cout << "\n=====================================================\n";
        }

        else if (selection == "4") {
            system("cls");
            cout << "=== Monitoring System ===\n";
            monitoringEvent();
        }

        // Option 5: Exit the staff system
        else if (selection == "5") {
            cout << "\n\n\nExiting the staff system. Goodbye!" << endl;
            break;
        }
        else {
            cout << "Invalid! Please select a valid number!\n\n\n" << endl;
        }
    }
}

// Function to register a new user and then direct to login.
void registerUser() {
    system("cls");
    string name, email, password;
    bool isMember;

    cout << "=== Registration ===\n";

    // Input and validate name
    while (true) {
        cout << "Enter your name: ";
        cin.ignore(); // Clear leftover newline from previous input
        getline(cin, name);

        if (name.empty()) {
            cout << "Error: Name cannot be empty. Please try again.\n";
        }
        else {
            break; // Exit loop if name is valid
        }
    }

    // Input and validate email.
    do {
        cout << "Enter your email: ";
        cin >> email;

        if (!isValidEmail(email)) {
            cout << "Invalid email format. Please try again.\n";
        }
        else if (users.find(email) != users.end()) {
            cout << "This email is already registered. Try logging in.\n";
            return;
        }
        else {
            break;
        }
    } while (true);

    // Input password.
    password = readPassword();

    if (password.empty()) {
        cout << "Error: Password cannot be empty.\n";
        return;
    }

    // Clear the buffer once here, before membership question
    cin.clear();
    cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    // Ask for membership.
    do {
        cout << "Do you want to become a member? (y/n): ";

        string input;
        if (!getline(cin, input) || input.empty()) {
            cout << "Invalid choice. Please enter 'y' or 'n'.\n";
            continue;
        }

        char memberChoice = tolower(input[0]);
        if (memberChoice == 'y') {
            isMember = true;
            cout << "Thank you for being a member!\n";
            break;
        }
        else if (memberChoice == 'n') {
            isMember = false;
            cout << "You are not a member. Consider joining to enjoy benefits!\n";
            break;
        }
        else {
            cout << "Invalid choice. Please enter 'y' or 'n'.\n";
        }

    } while (true);

    // Store the new user's details.
    users[email] = User(name, password, isMember); // Initialize the user with a constructor
    cout << "Registration successful! Redirecting to login...\n\n";

    // Redirect to login after successful registration.
    loginUser();
}

// Global map to store booked venues for each date
unordered_map<string, unordered_set<string>> venueBookings;  // Date -> reserved venues

void displayVenue(const unordered_set<string>& booked_places) {
    string venueStatus[8]; // Array to hold "RESERVED" or "EMPTY" status text dynamically

    // Fill the venueStatus array based on booked_places
    for (int i = 0; i < 8; i++) {
        string venue = "A" + to_string(i + 1);
        if (booked_places.find(venue) != booked_places.end()) {
            venueStatus[i] = "RESERVED"; // Status text without color codes
        }
        else {
            venueStatus[i] = "EMPTY"; // Status text without color codes
        }
    }

    // Set the width of each cell in the table
    const int cellWidth = 20;

    // Print the top border of the table
    cout << "+" << string(cellWidth, '-') << "+" << string(cellWidth, '-') << "+\n";

    // Print rows for venues and their statuses
    for (int i = 0; i < 4; i++) {
        // Calculate venue IDs
        string venueLeft = "A" + to_string(i + 1);
        string venueRight = "A" + to_string(i + 5);

        // Calculate padding for venue IDs (centered)
        int leftPadding = (cellWidth - venueLeft.size()) / 2;
        int rightPadding = (cellWidth - venueRight.size()) / 2;

        // Print venue IDs (centered)
        cout << "|" << string(leftPadding, ' ') << venueLeft << string(cellWidth - leftPadding - venueLeft.size(), ' ')
            << "|" << string(rightPadding, ' ') << venueRight << string(cellWidth - rightPadding - venueRight.size(), ' ') << "|\n";

        // Determine colors based on status
        string colorLeft = (venueStatus[i] == "RESERVED") ? "\033[1;31m" : "\033[1;32m"; // Red or Green
        string colorRight = (venueStatus[i + 4] == "RESERVED") ? "\033[1;31m" : "\033[1;32m"; // Red or Green
        string resetColor = "\033[0m"; // Reset color

        // Determine visible lengths
        int visibleLengthLeft = venueStatus[i].length();
        int visibleLengthRight = venueStatus[i + 4].length();

        // Calculate padding based on visible length
        int paddingLeft = (cellWidth - visibleLengthLeft) / 2;
        int paddingRight = (cellWidth - visibleLengthRight) / 2;

        // Print venue statuses (centered with colors)
        cout << "|" << string(paddingLeft, ' ') << colorLeft << venueStatus[i] << resetColor
            << string(cellWidth - paddingLeft - visibleLengthLeft, ' ')
            << "|" << string(paddingRight, ' ') << colorRight << venueStatus[i + 4] << resetColor
            << string(cellWidth - paddingRight - visibleLengthRight, ' ') << "|\n";

        // Print the bottom border of the table
        cout << "+" << string(cellWidth, '-') << "+" << string(cellWidth, '-') << "+\n";
    }
}


// Function to validate venue selection (ensure it's A1-A8)
bool isValidVenue(const string& venue) {
    return venue == "A1" || venue == "A2" || venue == "A3" || venue == "A4" ||
        venue == "A5" || venue == "A6" || venue == "A7" || venue == "A8";
}

// Function to register an event.
void registerEvent(const string& email) {
    system("cls");
    string date, birthday_name, place_of_birthday, timeInput;
    int participants;

    Event newEvent;

    // Ask the user to name their birthday party
    cout << "Name your birthday party: ";
    cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Only use this ONCE after a cin
    getline(cin, birthday_name);

    // Select party theme
        // Theme options as a string array
    const int THEME_COUNT = 5;
    string themes[THEME_COUNT] = {
        "\033[1;34m1. Winter Wonderland (e.g., Ice Skating, Snow Theme)\033[0m",   // Blue
    "\033[1;33m2. Circus or Carnival (e.g., Games, Popcorn, Cotton Candy)\033[0m", // Yellow
    "\033[1;32m3. Fantasy Adventure (e.g., Harry Potter, Lord of the Rings)\033[0m", // Green
    "\033[1;35m4. Gaming Party (e.g., Minecraft, Pokémon, Among Us)\033[0m", // Magenta
    "\033[1;36m5. Art and Craft Party (e.g., Painting, Pottery, DIY Crafts)\033[0m" // Cyan
    };

    // Select party theme
    int themeChoice = 0;
    while (true) {
        cout << "\nSelect your birthday themes:\n" << endl;
        for (int i = 0; i < THEME_COUNT; ++i) {
            cout << i + 1 << ". " << themes[i] << endl;  // Print each theme
        }

        cout << "Select your birthday party theme (e.g., 1, 2, 3): ";
        string input;
        cin >> input;

        try {
            themeChoice = stoi(input);  // Convert string to integer
            if (themeChoice >= 1 && themeChoice <= THEME_COUNT) {
                newEvent.themeChoice = themeChoice; // Store the numeric theme choice
                cout << "\nYou selected: " << getThemeName(newEvent.themeChoice) << endl; // Display the theme name
                break;
            }
            else {
                cout << "Invalid selection. Please try again.\n";
            }
        }
        catch (exception&) {
            cout << "Invalid input. Please enter a number between 1 and " << THEME_COUNT << ".\n";
        }
    }

    // Determine theme price
    switch (themeChoice) {
    case 1: newEvent.themePrice = 200.00; break;
    case 2: newEvent.themePrice = 300.00; break;
    case 3: newEvent.themePrice = 400.00; break;
    case 4: newEvent.themePrice = 250.00; break;
    case 5: newEvent.themePrice = 150.00; break;
    }
    cout << "Theme Price: RM " << newEvent.themePrice << endl;


    // Number of participants
    while (true) {
        cout << "\nEnter your number of participants (Maximum of 40 participants): ";
        if (cin >> participants && participants > 0 && participants <= 40) {
            cout << "Successfully selected!\n";
            break;
        }
        else {
            cout << "Invalid number! Please select participants between 1 and 40.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }

    // Select the event date
    while (true) {
        cout << "\nPlease select the birthday party date (eg.dd/mm/yyyy): ";
        cin >> date;
        // Call the date validation (check if it fits within range)
        if (is_valid_date(date)) {
            cout << "The date is successfully selected: " << date << endl;
            break;
        }
        else {
            cout << "Invalid date. Please make sure the date format dd/mm/yyyy and between 25/11/2024 and 01/12/2024.\n";
        }
    }

    // Venue booking status for the selected date
    unordered_set<string> booked_places;
    if (venueBookings.find(date) != venueBookings.end()) {
        booked_places = venueBookings[date];  // Get already reserved venues for the selected date
    }

    // Display the venue booking status
    displayVenue(booked_places);

    // Venue selection logic
    while (true) {
        cout << "\nPlease select a venue (A1-A8):\n";
        cout << "Available venues: ";

        // Display available venues
        for (int i = 1; i <= 8; ++i) {
            string venue = "A" + to_string(i);
            if (booked_places.find(venue) == booked_places.end()) {
                cout << venue << " ";
            }
        }
        cout << "\n";

        // Prompt the user to select a venue
        cout << "\nEnter the venue you want to choose (A1-A8): ";
        cin >> place_of_birthday;

        // Validate the venue and check if it's available
        if (isValidVenue(place_of_birthday)) {
            if (booked_places.find(place_of_birthday) == booked_places.end()) {
                booked_places.insert(place_of_birthday);  // Reserve the venue
                venueBookings[date] = booked_places;     // Update global reservation map
                cout << "Venue " << place_of_birthday << " has been successfully RESERVED!\n";
                break;  // Exit the loop once the venue is successfully booked
            }
            else {
                cout << "Venue " << place_of_birthday << " is already reserved for this date. Please choose another one.\n";
            }
        }
        else {
            cout << "Invalid venue selection! Please choose a valid place from A1 to A8.\n";
        }
    }


    // Event time selection
    while (true) {
        cout << "\n";
        cout << "--------------------------------------" << endl;
        cout << "          Event Time                 " << endl;
        cout << "--------------------------------------" << endl;
        cout << "1. 3:00 PM - 6:00 PM" << endl;
        cout << "2. 4:30 PM - 7:30 PM" << endl;
        cout << "3. 7:30 PM - 10:30 PM" << endl;
        cout << "Please select your event time (Press 1, 2, or 3): ";

        cin >> timeInput;

        // Check for valid time input
        if (timeInput == "1" || timeInput == "2" || timeInput == "3") {
            cout << "\n\nSuccessfully selected!\n";
            break;
        }
        else {
            cout << "Invalid selection! Please select a valid time.\n";
        }
    }

    // Create a new Event object and populate it
    newEvent.eventName = birthday_name;
    newEvent.eventDate = date;
    newEvent.eventPlace = place_of_birthday;
    newEvent.email = email; // Set the email for the event

    // Store eventTime in the Event struct, not the User struct
    if (timeInput == "1") {
        newEvent.eventTime = "3:00 PM - 6:00 PM";
    }
    else if (timeInput == "2") {
        newEvent.eventTime = "4:30 PM - 7:30 PM";
    }
    else if (timeInput == "3") {
        newEvent.eventTime = "7:30 PM - 10:30 PM";
    }

    // Add the new event to the user's events vector
    users[email].events.push_back(newEvent);  // Add event to the events list

    registeredEmails.push_back(email);

    cout << "Event registered successfully for " << birthday_name << " on " << date
        << " at " << place_of_birthday << ", time: " << newEvent.eventTime << ".\n";

    // After successfully adding the event, update the user's flag
    users[email].hasEventRegistered = true;

    // Show Event Marketing Options
    eventMarketing();

    Event& storedEvent = users[email].events.back();

    paymentCheckout(email, storedEvent);
}


bool is_valid_date(const string& date) {
    // Ensure the date matches the dd/mm/yyyy format using regex
    const regex dateRegex("^(0[1-9]|[12][0-9]|3[01])/(0[1-9]|1[0-2])/\\d{4}$");

    if (!regex_match(date, dateRegex)) {
        return false; // Invalid format
    }

    // Extract day, month, and year from the date string
    int day, month, year;
    char delimiter1, delimiter2;
    stringstream ss(date);
    ss >> day >> delimiter1 >> month >> delimiter2 >> year;

    // Basic date range check
    if ((year == 2024 && month == 11 && day >= 25 && day <= 30) ||
        (year == 2024 && month == 12 && day == 1)) {

        // Check for months with fewer days
        if ((month == 4 || month == 6 || month == 9 || month == 11) && day > 30) {
            return false; // April, June, September, November have 30 days
        }
        if (month == 2) {
            // Check for leap year
            bool isLeap = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
            if (isLeap && day > 29) return false;
            if (!isLeap && day > 28) return false;
        }
        return true;
    }
    return false; // Date not in the allowed range
}


// Function for Event Marketing
void eventMarketing() {
    cout << "\n=== Event Marketing ===\n";
    cout << "Special offers available for members:\n";
    cout << "\n1. 10% discount on event packages for members.\n";
    cout << "2. Free gift for the first 50 guests to register!\n";
    cout << "Enjoy exclusive promotions and offers!\n" << endl;
}


// Function to display food packages
void displayFoodPackages() {
    cout << "\n=== Available Food Packages ===\n";
    cout << "1. Basic Package - RM 188\n";
    cout << "   Includes:\n";
    cout << "   - Appetizer: Caesar Salad\n";
    cout << "   - Main Course: Grilled Chicken with Mashed Potatoes\n";
    cout << "   - Dessert: Chocolate Mousse\n";
    cout << "   - Beverage: Iced Lemon Tea\n\n";
    cout << "2. Premium Package - RM 388\n";
    cout << "   Includes:\n";
    cout << "   - Appetizer: Smoked Salmon Crostini\n";
    cout << "   - Main Course: Beef Tenderloin with Garlic Herb Butter\n";
    cout << "   - Dessert: Raspberry Cheesecake\n";
    cout << "   - Beverage: Freshly Squeezed Juice\n\n";
    cout << "3. Deluxe Package - RM 588\n";
    cout << "   Includes:\n";
    cout << "   - Appetizer: Lobster Bisque\n";
    cout << "   - Main Course: Grilled Lamb Chops with Mint Sauce\n";
    cout << "   - Dessert: Tiramisu\n";
    cout << "   - Beverage: Sparkling Wine or Mocktail\n\n";
}

void processCreditCardPayment(const string& email, double totalAmount, Event& event) {
    system("cls");
    string cardNumber;
    int expirationMonth, expirationYear, securityCode;
    double basePrice = 500.00;
    double foodPackagePrice; // Food package price

    if (users[email].foodChoice == "Basic Package") {
        foodPackagePrice = 188.00;
    }
    else if (users[email].foodChoice == "Premium Package") {
        foodPackagePrice = 388.00;
    }
    else if (users[email].foodChoice == "Deluxe Package") {
        foodPackagePrice = 588.00;
    }
    else {
        foodPackagePrice = 0.0; // Default to 0 if no valid package is selected
    }

    double totalBeforeDiscount = basePrice + event.themePrice + foodPackagePrice; // Total before discount
    double discount = users[email].isMember ? (totalBeforeDiscount * 0.10) : 0.0; // Discount
    double finalAmount = totalBeforeDiscount - discount; // Final amount after discount

    // Display header
    cout << "=========================\n";
    cout << "Debit/Credit Card Payment\n";
    cout << "=========================\n";

    // Card input validation code remains the same...
    while (true) {
        cout << "\nEnter your card number (16 digits): ";
        cin >> cardNumber;
        if (cardNumber.length() == 16 && cardNumber.find_first_not_of("0123456789") == string::npos) {
            break;
        }
        else {
            cout << "Invalid card number! It must be 16 numeric digits. Please try again.\n";
        }
    }

    while (true) {
        cout << "Enter expiration month (MM): ";
        if (cin >> expirationMonth && expirationMonth >= 1 && expirationMonth <= 12) {
            break;
        }
        else {
            cout << "Invalid input! Please enter a numeric value between 1 and 12.\n";
            cin.clear(); // Clear the error flag
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Ignore invalid input
        }
    }

    while (true) {
        cout << "Enter expiration year (YYYY): ";
        if (cin >> expirationYear && expirationYear >= 2024 && expirationYear <= 2030) {
            break;
        }
        else {
            cout << "Invalid input! Please enter a numeric value between 2024 and 2030.\n";
            cin.clear(); // Clear the error flag
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Ignore invalid input
        }
    }

    while (true) {
        cout << "Enter security code (CVV - 3 digits): ";
        cin >> securityCode;
        if (cin.fail() || to_string(securityCode).length() != 3) {
            cout << "Invalid input! Please enter exactly 3 digits.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        break;
    }

    // Simulate Processing
    cout << "\nProcessing your card details...\n";
    this_thread::sleep_for(chrono::seconds(2));

    // Show complete payment breakdown
    cout << endl;
    cout << "=========================\n";
    cout << "       Payment Details   \n";
    cout << "=========================\n";
    cout << "Card Number: **** **** **** " << cardNumber.substr(12, 4) << endl;
    cout << "Expiration Date: " << (expirationMonth < 10 ? "0" : "")
        << expirationMonth << "/" << expirationYear << endl;
    cout << "Security Code: ***\n";
    cout << "-------------------------\n";
    cout << "Base Price     : RM " << fixed << setprecision(2) << basePrice << endl;
    cout << "Theme Price    : RM " << fixed << setprecision(2) << event.themePrice << endl;
    cout << "Food Package   : RM " << fixed << setprecision(2) << foodPackagePrice << endl;
    cout << "-------------------------\n";
    cout << "Total before discount: RM " << fixed << setprecision(2) << totalBeforeDiscount << endl;
    if (users[email].isMember) {
        cout << "Member Discount (10%): -RM " << fixed << setprecision(2) << discount << endl;
    }
    cout << "-------------------------\n";
    cout << "Final Amount: RM " << fixed << setprecision(2) << finalAmount << endl;
    cout << "=========================\n";

    // Ask for confirmation
    char confirmChoice;
    do {
        cout << "\nDo you want to confirm the payment? (y/n): ";
        cin >> confirmChoice;

        if (confirmChoice == 'y' || confirmChoice == 'Y') {
            cout << "Payment successful! Your event is now confirmed.\n";
            event.isPaid = true;
            // Only generate receipt if payment is confirmed
            generateReceipt(email, event, basePrice, event.themePrice, totalAmount);
            break;
        }
        else if (confirmChoice == 'n' || confirmChoice == 'N') {
            cout << "Payment canceled. Your transaction was not processed.\n";
            break;
        }
        else {
            cout << "Invalid choice! Please enter 'y' or 'n'.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    } while (true);
}

// Function to simulate the E-wallet payment
void processEwalletPayment(const string& email, double totalAmount, Event& event) {
    system("cls");
    string phoneNumber;
    string pinNumber;
    double basePrice = 500.00;
    double foodPackagePrice; // Food package price

    if (users[email].foodChoice == "Basic Package") {
        foodPackagePrice = 188.00;
    }
    else if (users[email].foodChoice == "Premium Package") {
        foodPackagePrice = 388.00;
    }
    else if (users[email].foodChoice == "Deluxe Package") {
        foodPackagePrice = 588.00;
    }
    else {
        foodPackagePrice = 0.0; // Default to 0 if no valid package is selected
    }

    double totalBeforeDiscount = basePrice + event.themePrice + foodPackagePrice; // Total before discount
    double discount = users[email].isMember ? (totalBeforeDiscount * 0.10) : 0.0; // Discount
    double finalAmount = totalBeforeDiscount - discount; // Final amount after discount

    // Display header
    cout << "=================\n";
    cout << "E-wallet Payment\n";
    cout << "=================\n";

    // Phone number validation remains the same...
    while (true) {
        cout << "Enter your phone number: +60 ";
        cin >> phoneNumber;
        if (phoneNumber.length() >= 9 && phoneNumber.length() <= 10 &&
            all_of(phoneNumber.begin(), phoneNumber.end(), ::isdigit)) {
            break;
        }
        else {
            cout << "Invalid phone number! It must be 9 or 10 digits long and numeric.\n";
        }
    }

    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cout << "Enter your 6-digit PIN: ";
    pinNumber = hiddenInput(6);
    cout << endl;

    cout << "\nProcessing your E-wallet payment...\n";
    this_thread::sleep_for(chrono::seconds(2));

    // Show complete payment breakdown
    cout << endl;
    cout << "=========================\n";
    cout << "       Payment Details   \n";
    cout << "=========================\n";
    cout << "Phone Number: +60 ****" << phoneNumber.substr(phoneNumber.length() - 4) << endl;
    cout << "-------------------------\n";
    cout << "Base Price     : RM " << fixed << setprecision(2) << basePrice << endl;
    cout << "Theme Price    : RM " << fixed << setprecision(2) << event.themePrice << endl;
    cout << "Food Package   : RM " << fixed << setprecision(2) << foodPackagePrice << endl;
    cout << "-------------------------\n";
    cout << "Total before discount: RM " << fixed << setprecision(2) << totalBeforeDiscount << endl;
    if (users[email].isMember) {
        cout << "Member Discount (10%): -RM " << fixed << setprecision(2) << discount << endl;
    }
    cout << "-------------------------\n";
    cout << "Final Amount: RM " << fixed << setprecision(2) << finalAmount << endl;
    cout << "=========================\n";

    // Confirmation and receipt handling
    char confirmChoice;
    do {
        cout << "\nDo you want to confirm the payment? (y/n): ";
        cin >> confirmChoice;

        if (confirmChoice == 'y' || confirmChoice == 'Y') {
            cout << "Payment successful! Your event is now confirmed.\n";
            event.isPaid = true;
            // Only generate receipt if payment is confirmed
            generateReceipt(email, event, basePrice, event.themePrice, totalAmount);
            break;
        }
        else if (confirmChoice == 'n' || confirmChoice == 'N') {
            cout << "Payment canceled. Your transaction was not processed.\n";
            break;
        }
        else {
            cout << "Invalid choice! Please enter 'y' or 'n'.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    } while (true);
}

void processOnlineBankingPayment(const string& email, double totalAmount, Event& event) {
    system("cls");
    string accountNumber, bankPassword;
    int bankChoice;
    double basePrice = 500.00;
    double foodPackagePrice; // Food package price

    if (users[email].foodChoice == "Basic Package") {
        foodPackagePrice = 188.00;
    }
    else if (users[email].foodChoice == "Premium Package") {
        foodPackagePrice = 388.00;
    }
    else if (users[email].foodChoice == "Deluxe Package") {
        foodPackagePrice = 588.00;
    }
    else {
        foodPackagePrice = 0.0; // Default to 0 if no valid package is selected
    }

    double totalBeforeDiscount = basePrice + event.themePrice + foodPackagePrice; // Total before discount
    double discount = users[email].isMember ? (totalBeforeDiscount * 0.10) : 0.0; // Discount
    double finalAmount = totalBeforeDiscount - discount; // Final amount after discount

    const vector<string> banks = {
        "Alliance Bank", "AmBank", "CIMB Bank",
        "Hong Leong Bank", "Maybank", "Public Bank", "RHB Bank"
    };

    // Bank selection and validation remains the same...
    while (true) {
        cout << "\n======================\n";
        cout << "Online Banking Payment\n";
        cout << "======================\n";
        cout << "Select your bank (Enter the number):\n";
        for (size_t i = 0; i < banks.size(); ++i) {
            cout << i + 1 << ". " << banks[i] << "\n";
        }
        cout << "Your choice (1-7): ";
        cin >> bankChoice;

        if (cin.fail()) {
            cin.clear(); // Clear the error flag
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Discard invalid input
            cout << "Invalid input! Please enter a number between 1 and 7.\n";
            continue; // Prompt the user again
        }

        if (bankChoice >= 1 && bankChoice <= 7) {
            break; // Valid choice
        }
        else {
            cout << "Invalid choice! Please choose a bank from the list (1-7).\n";
        }
    }

    string selectedBank = banks[bankChoice - 1];

    // Account validation remains the same...
    while (true) {
        cout << "Enter your bank account number (10-12 digits): ";
        cin >> accountNumber;
        if (accountNumber.length() >= 10 && accountNumber.length() <= 12 &&
            accountNumber.find_first_not_of("0123456789") == string::npos) {
            break;
        }
        else {
            cout << "Invalid account number! It must be 10-12 numeric digits. Please try again.\n";
        }
    }

    regex passwordRegex("^[a-zA-Z0-9]+$");
    while (true) {
        cout << "Enter your bank password (letters and numbers only): ";
        bankPassword = hiddenBankPasswordInput();
        cout << endl;

        if (regex_match(bankPassword, passwordRegex)) {
            break;
        }
        else {
            cout << "Invalid password format! Password must contain only letters and numbers. Try again.\n";
        }
    }

    cout << "\nProcessing your Online Banking payment with " << selectedBank << "...\n";
    this_thread::sleep_for(chrono::seconds(2));

    // Show complete payment breakdown
    cout << endl;
    cout << "=========================\n";
    cout << "       Payment Details   \n";
    cout << "=========================\n";
    cout << "Bank: " << selectedBank << endl;
    cout << "Account Number: **** **** " << accountNumber.substr(accountNumber.length() - 4) << endl;
    cout << "-------------------------\n";
    cout << "Base Price     : RM " << fixed << setprecision(2) << basePrice << endl;
    cout << "Theme Price    : RM " << fixed << setprecision(2) << event.themePrice << endl;
    cout << "Food Package   : RM " << fixed << setprecision(2) << foodPackagePrice << endl;
    cout << "-------------------------\n";
    cout << "Total before discount: RM " << fixed << setprecision(2) << totalBeforeDiscount << endl;
    if (users[email].isMember) {
        cout << "Member Discount (10%): -RM " << fixed << setprecision(2) << discount << endl;
    }
    cout << "-------------------------\n";
    cout << "Final Amount: RM " << fixed << setprecision(2) << finalAmount << endl;
    cout << "=========================\n";

    // Confirmation and receipt handling
    char confirmChoice;
    do {
        cout << "\nDo you want to confirm the payment? (y/n): ";
        cin >> confirmChoice;

        if (confirmChoice == 'y' || confirmChoice == 'Y') {
            cout << "Payment successful! Your event is now confirmed.\n";
            event.isPaid = true;
            // Only generate receipt if payment is confirmed
            generateReceipt(email, event, basePrice, event.themePrice, totalAmount);
            break;
        }
        else if (confirmChoice == 'n' || confirmChoice == 'N') {
            cout << "Payment canceled. Your transaction was not processed.\n";
            break;
        }
        else {
            cout << "Invalid choice! Please enter 'y' or 'n'.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    } while (true);
}

// Function for Payment Checkout
void paymentCheckout(const string& email, Event& event) {
    int foodChoice;
    double basePrice = 500.00;  // Base price for the event in RM
    double themePrice = event.themePrice; // Use the already stored theme price
    double foodPackagePrice = 0.0;
    double subtotal = basePrice + themePrice; // Start with base price + theme

    // Explain the base price to the user
    cout << "\nBase Price (RM " << basePrice << "):\n";
    cout << "   - Venue reservation\n";
    cout << "   - Basic decorations\n";
    cout << "   - Event coordination\n" << endl;

    // Display initial prices
    cout << "Base Price: RM " << fixed << setprecision(2) << basePrice << " (Includes venue reservation, decorations, etc.)\n";
    cout << "Theme Price: RM " << fixed << setprecision(2) << event.themePrice << endl;

    displayFoodPackages(); // Show the food packages to the user

    // Choose food package
    while (true) {
        cout << "Choose your food package (1/2/3): ";
        cin >> foodChoice;

        if (cin.fail() || foodChoice < 1 || foodChoice > 3) {
            cout << "Invalid choice. Please choose 1, 2, or 3.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
        else {
            // Store the user's food package choice and calculate price
            switch (foodChoice) {
            case 1:
                users[email].foodChoice = "Basic Package";
                foodPackagePrice = 188.00;
                break;
            case 2:
                users[email].foodChoice = "Premium Package";
                foodPackagePrice = 388.00;
                break;
            case 3:
                users[email].foodChoice = "Deluxe Package";
                foodPackagePrice = 588.00;
                break;
            }
            break; // Exit the loop
        }
    }

    // Calculate and display the bill breakdown
    cout << "\n=== Bill Breakdown ===\n";
    cout << "Base Price      : RM " << fixed << setprecision(2) << basePrice << endl;
    cout << "Theme Price     : RM " << fixed << setprecision(2) << themePrice << endl;
    cout << "Food Package    : RM " << fixed << setprecision(2) << foodPackagePrice << endl;
    cout << "-------------------\n";
    double totalBeforeDiscount = basePrice + themePrice + foodPackagePrice;
    cout << "Total before discount: RM " << fixed << setprecision(2) << totalBeforeDiscount << endl;

    // Calculate and apply discount for members
    double discount = 0.0;
    if (users[email].isMember) {
        discount = totalBeforeDiscount * 0.10;
        cout << "Member Discount (10%): -RM " << fixed << setprecision(2) << discount << endl;
    }

    double finalTotal = totalBeforeDiscount - discount;
    cout << "-------------------\n";
    cout << "Final Total     : RM " << fixed << setprecision(2) << finalTotal << endl;
    cout << "===================\n\n";

    // Payment method selection
    int paymentChoice;
    cout << "Choose payment method:\n1. Debit/Credit Card\n2. E-wallet\n3. Online Banking\n";
    cin >> paymentChoice;

    if (paymentChoice == 1) {
        processCreditCardPayment(email, finalTotal, event);
    }
    else if (paymentChoice == 2) {
        processEwalletPayment(email, finalTotal, event);
    }
    else if (paymentChoice == 3) {
        processOnlineBankingPayment(email, finalTotal, event);
    }
    else {
        cout << "Invalid payment method. Payment failed.\n";
        return;
    }

    // After payment processing, check if payment was successful
    if (event.isPaid) {
        // Update the Event's totalAmount
        event.totalAmount = finalTotal;

        // Update the User's totalAmount (accumulates across multiple events)
        users[email].totalAmount += finalTotal;

        createAdvertisement(event); // Only called if payment is successful
    }
    else {
        cout << "Payment was not successful. You will not be prompted to generate an invitation letter.\n";
    }
}

//Function for Generate Receipt 
void generateReceipt(const string& email, Event& event, double basePrice, double themePrice, double totalAmount) {
    double foodPackagePrice; // Food package price
    // Assign the correct food package price based on user's selection
    if (users[email].foodChoice == "Basic Package") {
        foodPackagePrice = 188.00;
    }
    else if (users[email].foodChoice == "Premium Package") {
        foodPackagePrice = 388.00;
    }
    else if (users[email].foodChoice == "Deluxe Package") {
        foodPackagePrice = 588.00;
    }
    else {
        foodPackagePrice = 0.0; // Default to 0 if no valid package is selected
    }

    // Calculate totals
    double totalBeforeDiscount = basePrice + themePrice + foodPackagePrice;
    double discount = (users[email].isMember) ? (totalBeforeDiscount * 0.10) : 0.0; // Discount (10% for members)
    double finalAmount = totalBeforeDiscount - discount; // Final amount after discount

    // Display the receipt
    cout << "\n========== Payment Receipt ==========\n";
    cout << "Customer Name  : " << users[email].name << endl;
    cout << "Theme          : " << getThemeName(event.themeChoice) << endl;
    cout << "Event Name     : " << event.eventName << endl;
    cout << "Event Date     : " << event.eventDate << endl;
    cout << "Event Place    : " << event.eventPlace << endl;
    cout << "Event Time     : " << event.eventTime << endl;
    cout << "-------------------------------------\n";
    cout << "Base Price         : RM " << fixed << setprecision(2) << basePrice << endl;
    cout << "Theme Price        : RM " << fixed << setprecision(2) << themePrice << endl;
    cout << "Food Package       : " << users[email].foodChoice << " (RM " << fixed << setprecision(2) << foodPackagePrice << ")" << endl;
    cout << "-------------------------------------\n";
    cout << "Original Amount    : RM " << fixed << setprecision(2) << totalBeforeDiscount << endl;
    cout << "Discount Applied   : RM " << fixed << setprecision(2) << discount << endl;
    cout << "Amount Paid        : RM " << fixed << setprecision(2) << finalAmount << endl;
    cout << "-------------------------------------\n";
    cout << "Company Contact    : 03-2031 1234\n";
    cout << "Company Email      : support@company.com\n";
    cout << "=====================================\n";
    cout << "Thank you for your payment!\n";
}

void createAdvertisement(Event& event) {
    char choiceFlag; // Determine whether the user wants an invitation letter
    int choice = 0;

    cout << "\nDo you want to generate an invitation letter? (y/n): ";
    do {
        cin >> choiceFlag;

        if (choiceFlag != 'y' && choiceFlag != 'Y' && choiceFlag != 'n' && choiceFlag != 'N') {
            cout << "Invalid input! Please enter 'y' or 'n': ";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    } while (choiceFlag != 'y' && choiceFlag != 'Y' && choiceFlag != 'n' && choiceFlag != 'N');

    if (choiceFlag == 'y' || choiceFlag == 'Y') {
        do {
            // Display available invitation templates
            cout << "\n==========================================\n";
            cout << "|         Invitation Templates           |\n";
            cout << "==========================================\n";
            cout << "| 1. Balloon Letter                      |\n";
            cout << "|    - A festive invitation featuring    |\n";
            cout << "|      colorful balloons.                |\n";
            cout << "|                                        |\n";
            cout << "| 2. Birthday Cake Letter                |\n";
            cout << "|    - A delightful invitation adorned   |\n";
            cout << "|      with a birthday cake illustration.|\n";
            cout << "|                                        |\n";
            cout << "| 3. Cute Puppy Letter                   |\n";
            cout << "|    - An adorable invitation with a     |\n";
            cout << "|      cute puppy motif.                 |\n";
            cout << "==========================================\n";

            // Prompt user to select a template
            cout << "\nPlease select the template by entering the corresponding number (1-3): ";
            cin >> choice;

            if (cin.fail() || choice < 1 || choice > 3) {
                cout << "Invalid selection! Please select a number between 1 and 3.\n";
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
            else {
                event.invitationChoice = choice; // Store the user's choice
                event.isInvitationGenerated = true; // Mark invitation as generated
                cout << "You have selected template #" << choice << ".\n";
            }
        } while (choice < 1 || choice > 3); // Loop until a valid choice is made

        // Display the invitation immediately
        cout << "\n=== Generated Invitation Letter ===\n";
        printInvitation(users[event.email]);
    }
    else {
        cout << "You have chosen not to generate an invitation letter.\n";
    }
}

void staffPrintInvitation() {
    bool hasEvents = false;

    cout << "=============== Staff View: Invitations ===============\n";

    // Iterate through all users
    for (const auto& entry : users) {
        const User& user = entry.second;

        // Skip users without any events
        if (user.events.empty()) {
            continue;
        }

        bool hasValidEvent = false;

        for (size_t i = 0; i < user.events.size(); ++i) {
            const Event& event = user.events[i];

            // Check if the invitation was generated for the event
            if (!event.isInvitationGenerated) {
                continue; // Skip events without generated invitations
            }

            if (!hasValidEvent) {
                // Print user details only if they have at least one valid event
                cout << "\n========================================================\n";
                cout << "| User Name  : " << user.name << "\n";
                cout << "| User Email : " << entry.first << "\n";
                cout << "========================================================\n";
                hasValidEvent = true;
            }

            hasEvents = true; // At least one event exists

            cout << endl;
            cout << "================================================\n";
            cout << "|                Invitation Letter             |\n";
            cout << "================================================\n";
            cout << "| Organiser  | " << setw(32) << left << user.name << "|\n";
            cout << "| Event Name | " << setw(32) << left << event.eventName << "|\n";
            cout << "| Date       | " << setw(32) << left << event.eventDate << "|\n";
            cout << "| Time       | " << setw(32) << left << event.eventTime << "|\n";
            cout << "| Theme      | " << setw(32) << left << getThemeName(event.themeChoice) << "|\n";
            cout << "| Location   | " << setw(32) << left << event.eventPlace << "|\n";
            cout << "================================================\n";

            // Display the invitation format based on `invitationChoice`
            switch (event.invitationChoice) {
            case 1:
                cout << "\033[1;31m"; // Red color
                cout << "|                  ,,,,,,,,,,,,,,              |\n";
                cout << "|              .;;;;;;;;;;;;;;;;;;;,.          |\n";
                cout << "|            .;;;;;;;;;;;;;;;;;;;;;;;;,        |\n";
                cout << "|          .;;;;;;;;;;;;;;;;;;;;;;;;;;;;.      |\n";
                cout << "|          ;;;;;@;;;;;;;;;;;;;;;;;;;;;;;;      |\n";
                cout << "|          ;;;;@@;;;;;;;;;;;;;;;;;;;;;;;;      |\n";
                cout << "|          ;;;;@@;;;;;;;;;;;;;;;;;;;;;;;;      |\n";
                cout << "|          `;;;;@;;;;;;;;;;;;;;;@;;;;;;;'      |\n";
                cout << "|           `;;;;;;;;;;;;;;;;;;;@@;;;;;'       |\n";
                cout << "|             `;;;;;;;;;;;;;;;;@@;;;;'         |\n";
                cout << "|               `;;;;;;;;;;;;;@;;;;'           |\n";
                cout << "|            Happy Birthday To You!            |\n";
                cout << "|                  `;;;;;;;;;;;;'              |\n";
                cout << "|                     `;;;;;;'                 |\n";
                cout << "|                        ;;                    |\n";
                cout << "|                        `                     |\n";
                cout << "|                       `                      |\n";
                cout << "|                      `                       |\n";
                cout << "================================================\n";
                cout << "\033[0m";  // Reset color
                break;

            case 2:
                cout << "\033[1;33m";  // Yellow color
                cout << "|                                              |\n";
                cout << "|              ()  ()  ()                      |\n";
                cout << "|              ||  ||  ||                      |\n";
                cout << "|              ||  ||  ||                      |\n";
                cout << "|           |==============|                   |\n";
                cout << "|          |================|                  |\n";
                cout << "|         |==================|                 |\n";
                cout << "|        |====================|                |\n";
                cout << "|           Happy Birthday!!!                  |\n";
                cout << "|                                              |\n";
                cout << "================================================\n";
                cout << "\033[0m";  // Reset color
                break;

            case 3:
                cout << "\033[1;34m";  // Blue color
                cout << "|                                              |\n";
                cout << "|         __                 o-\'\'|\\_____)      |\n";
                cout << "|    (___()'\`; Happy Birthday \\_/|_)     )     |\n";
                cout << "|    /,    /\`                    \\  __  /      |\n";
                cout << "|    \\\" --\\\\                     (_/ (_/       |\n";
                cout << "|                                              |\n";
                cout << "================================================\n";
                cout << "\033[0m";  // Reset color
                break;

            default:
                cout << "\nNo invitation template selected for this event.\n";
                break;
            }
        }
    }

    // If no events are found, display a message
    if (!hasEvents) {
        cout << "\nNo events found for any user.\n";
    }
}

void printInvitation(const User& user) {
    // Check if the user has any registered events
    if (user.events.empty()) {
        cout << "You have no registered events.\n";
        return;
    }

    // Check if any invitations have been generated
    bool hasInvitation = false;
    for (const Event& event : user.events) {
        if (event.isInvitationGenerated) {
            hasInvitation = true;
            break;
        }
    }

    // If no invitations have been generated, inform the user and exit
    if (!hasInvitation) {
        cout << "No invitations generated for your events.\n";
        return;
    }

    // Display invitations for events where an invitation was generated
    for (const Event& event : user.events) {
        if (!event.isInvitationGenerated) {
            continue; // Skip events without invitations
        }
        cout << "\n================================================\n";
        cout << "|                Invitation Letter             |\n";
        cout << "================================================\n";
        cout << "| Organiser  | " << setw(32) << left << user.name << "|\n";
        cout << "| Event Name | " << setw(32) << left << event.eventName << "|\n";
        cout << "| Date       | " << setw(32) << left << event.eventDate << "|\n";
        cout << "| Time       | " << setw(32) << left << event.eventTime << "|\n";
        cout << "| Theme      | " << setw(32) << left << getThemeName(event.themeChoice) << "|\n";
        cout << "| Location   | " << setw(32) << left << event.eventPlace << "|\n";
        cout << "================================================\n";
        cout << "|                                              |\n";

        switch (event.invitationChoice) {
        case 1:
            cout << "\033[1;31m"; // Red color
            cout << "|                  ,,,,,,,,,,,,,,              |\n";
            cout << "|              .;;;;;;;;;;;;;;;;;;;,.          |\n";
            cout << "|            .;;;;;;;;;;;;;;;;;;;;;;;;,        |\n";
            cout << "|          .;;;;;;;;;;;;;;;;;;;;;;;;;;;;.      |\n";
            cout << "|          ;;;;;@;;;;;;;;;;;;;;;;;;;;;;;;      |\n";
            cout << "|          ;;;;@@;;;;;;;;;;;;;;;;;;;;;;;;      |\n";
            cout << "|          ;;;;@@;;;;;;;;;;;;;;;;;;;;;;;;      |\n";
            cout << "|          `;;;;@;;;;;;;;;;;;;;;@;;;;;;;'      |\n";
            cout << "|           `;;;;;;;;;;;;;;;;;;;@@;;;;;'       |\n";
            cout << "|             `;;;;;;;;;;;;;;;;@@;;;;'         |\n";
            cout << "|               `;;;;;;;;;;;;;@;;;;'           |\n";
            cout << "|            Happy Birthday To You!            |\n";
            cout << "|                  `;;;;;;;;;;;;'              |\n";
            cout << "|                     `;;;;;;'                 |\n";
            cout << "|                        ;;                    |\n";
            cout << "|                        `                     |\n";
            cout << "|                       `                      |\n";
            cout << "|                      `                       |\n";
            cout << "================================================\n";
            cout << "\033[0m";  // Reset color
            break;

        case 2:
            cout << "\033[1;33m";  // Yellow color
            cout << "|                                              |\n";
            cout << "|              ()  ()  ()                      |\n";
            cout << "|              ||  ||  ||                      |\n";
            cout << "|              ||  ||  ||                      |\n";
            cout << "|           |==============|                   |\n";
            cout << "|          |================|                  |\n";
            cout << "|         |==================|                 |\n";
            cout << "|        |====================|                |\n";
            cout << "|           Happy Birthday!!!                  |\n";
            cout << "|                                              |\n";
            cout << "================================================\n";
            cout << "\033[0m";  // Reset color
            break;

        case 3:
            cout << "\033[1;34m";  // Blue color
            cout << "|                                              |\n";
            cout << "|         __                 o-\'\'|\\_____)      |\n";
            cout << "|    (___()'\`; Happy Birthday \\_/|_)     )     |\n";
            cout << "|    /,    /\`                    \\  __  /      |\n";
            cout << "|    \\\" --\\\\                     (_/ (_/       |\n";
            cout << "|                                              |\n";
            cout << "================================================\n";
            cout << "\033[0m";  // Reset color
            break;

        default:
            cout << "Unexpected Error!\n";

        }
    }
}

void monitoringEvent() {
    system("cls");

    // Check if there are any registered users
    if (users.empty()) {
        cout << "No users have registered accounts.\n";
        return;
    }

    cout << "=== Monitoring System ===\n";

    // Iterate through all users
    int userIndex = 1;
    vector<string> userEmails; // To store user emails for selection later
    for (const auto& entry : users) {
        const string& email = entry.first;
        const User& user = entry.second;

        // Skip staff accounts
        if (email == "staff@gmail.com") continue;

        userEmails.push_back(email); // Store email for later access

        cout << "\nUser #" << userIndex << ":\n";
        cout << "-----------------------------------\n";
        cout << "Name         : " << user.name << "\n";
        cout << "Email        : " << email << "\n";
        cout << "Membership   : " << (user.isMember ? "Yes" : "No") << "\n";

        // Check if the user has registered events
        if (user.events.empty()) {
            cout << "Events       : No events registered.\n";
        }
        else {
            cout << "\nRegistered Events:\n";
            for (size_t i = 0; i < user.events.size(); ++i) {
                const Event& event = user.events[i];
                cout << "  \nEvent #" << i + 1 << ":\n";
                cout << "    Name       : " << event.eventName << "\n";
                cout << "    Theme      : " << getThemeName(event.themeChoice) << "\n";
                cout << "    Date       : " << event.eventDate << "\n";
                cout << "    Venue      : " << event.eventPlace << "\n";
                cout << "    Time       : " << event.eventTime << "\n";
                cout << "    Paid       : " << (event.isPaid ? "Yes" : "No") << "\n";
            }
        }

        userIndex++;
    }

    // Allow staff to modify events
    cout << "\nWould you like to modify or delete an event? (y/n): ";
    char choice;
    cin >> choice;

    if (tolower(choice) == 'y') {
        int selectedUserIndex, selectedEventIndex;

        // Select a user
        while (true) {
            cout << "\nSelect the user number (1-" << userEmails.size() << "): ";
            cin >> selectedUserIndex;

            if (cin.fail() || selectedUserIndex < 1 || selectedUserIndex > userEmails.size()) {
                cout << "Invalid input! Please select a valid user number.\n";
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
            else {
                break;
            }
        }

        string selectedUserEmail = userEmails[selectedUserIndex - 1];
        User& selectedUser = users[selectedUserEmail];

        // Check if the selected user has events
        if (selectedUser.events.empty()) {
            cout << "This user has no registered events.\n";
            return;
        }

        // Select an event
        while (true) {
            cout << "\nSelect the event number to modify/delete (1-" << selectedUser.events.size() << "): ";
            cin >> selectedEventIndex;

            if (cin.fail() || selectedEventIndex < 1 || selectedEventIndex > selectedUser.events.size()) {
                cout << "Invalid input! Please select a valid event number.\n";
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
            else {
                break;
            }
        }

        Event& selectedEvent = selectedUser.events[selectedEventIndex - 1];

        // Modify or delete event
        cout << "\nWhat would you like to do?\n";
        cout << "1. Modify Event\n";
        cout << "2. Delete Event\n";
        cout << "Enter your choice: ";
        int action;
        cin >> action;

        if (action == 1) {
            // Modify event
            string newName, newDate, newVenue, newTime;
            int newTheme;

            cout << "Enter new name (or press Enter to skip): ";
            cin.ignore();
            getline(cin, newName);
            if (!newName.empty()) selectedEvent.eventName = newName;

            cout << "Enter new date (dd/mm/yyyy) or press Enter to skip: ";
            getline(cin, newDate);
            if (!newDate.empty() && is_valid_date(newDate)) {
                venueBookings[selectedEvent.eventDate].erase(selectedEvent.eventPlace); // Release old venue
                selectedEvent.eventDate = newDate; // Update event date
            }

            cout << "Enter new venue (A1-A8) or press Enter to skip: ";
            getline(cin, newVenue);
            if (!newVenue.empty() && isValidVenue(newVenue)) {
                venueBookings[selectedEvent.eventDate].erase(selectedEvent.eventPlace); // Release old venue
                selectedEvent.eventPlace = newVenue; // Update venue
            }

            cout << "Enter new time (1: 3-6 PM, 2: 4:30-7:30 PM, 3: 7:30-10:30 PM) or press Enter to skip: ";
            getline(cin, newTime);
            if (!newTime.empty()) {
                if (newTime == "1") selectedEvent.eventTime = "3:00 PM - 6:00 PM";
                else if (newTime == "2") selectedEvent.eventTime = "4:30 PM - 7:30 PM";
                else if (newTime == "3") selectedEvent.eventTime = "7:30 PM - 10:30 PM";
            }

            cout << "Event modified successfully.\n";
        }
        else if (action == 2) {
            // Delete event
            venueBookings[selectedEvent.eventDate].erase(selectedEvent.eventPlace); // Release venue
            selectedUser.events.erase(selectedUser.events.begin() + (selectedEventIndex - 1)); // Delete event

            cout << "Event deleted successfully.\n";
        }
        else {
            cout << "Invalid action. Returning to menu.\n";
        }
    }
    else {
        cout << "Returning to menu.\n";
    }
}


// Function to handle the event menu after login.
void eventMenu(const string& email) {
    system("cls");
    int choice;

    while (true) {
        cout << "\n=== Event Menu ===\n";
        cout << "1. Register Event\n";
        cout << "2. Check Event Status\n";
        cout << "3. Submit Feedback\n";
        cout << "4. Check Invitation Letter\n";
        cout << "5. Exit\n";
        cout << "Choose an option: ";
        cin >> choice;

        // Input validation
        if (cin.fail()) {
            cout << "Invalid input! Please enter a valid number.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        switch (choice) {
        case 1:
            registerEvent(email); // Event registration
            break;

        case 2: {
            // Check if the user has registered for any events
            if (users[email].events.empty()) {
                cout << "\nYou have not registered for any events yet.\n";
            }
            else {
                system("cls");
                cout << "\n=== Your Registered Events ===\n";

                // Display the registered events with details
                for (size_t i = 0; i < users[email].events.size(); ++i) {
                    cout << "\nEvent #" << i + 1 << " Details:" << endl;

                    // Display payment status
                    if (users[email].events[i].isPaid) {
                        cout << "Payment Status: \033[1;32mSuccessful\033[0m" << endl;
                    }
                    else {
                        cout << "Payment Status: \033[1;31mPending\033[0m" << endl;
                    }


                    // Print event details
                    cout << "----------------------------------" << endl;
                    cout << "Event Name  : " << users[email].events[i].eventName << endl;
                    cout << "Event Date  : " << users[email].events[i].eventDate << endl;
                    cout << "Event Place : " << users[email].events[i].eventPlace << endl;
                    cout << "Event Time  : " << users[email].events[i].eventTime << endl;
                    cout << "Food Package: " << users[email].foodChoice << endl;
                    cout << "Total Amount Paid: RM "
                        << fixed << setprecision(2) << users[email].totalAmount << endl;
                    cout << "----------------------------------" << endl;
                }
            }
            break;
        }

        case 3:
            submitFeedback(email); // Call feedback submission
            break;

        case 4:
            printInvitation(users[email]);
            break;

        case 5:
            cout << "Thank you for using the system. Goodbye!\n";
            return;

        default:
            cout << "Invalid choice. Please try again.\n";
            break;
        }
    }
}

void submitFeedback(const string& email) {
    system("cls");

    // Check if the user exists
    if (users.find(email) == users.end()) {
        cout << "Invalid user. Feedback cannot be submitted.\n";
        return;
    }

    User& user = users[email];

    // Check if user has registered events
    if (user.events.empty()) {
        cout << "You need to have registered and attended an event before submitting feedback.\n";
        return;
    }

    cout << "=== Feedback Submission ===\n\n";

    // Show previous feedback if it exists
    if (!user.feedback.empty()) {
        cout << "Your previous feedback:\n";
        cout << "----------------------\n";
        cout << "Rating: ";
        displayStars(user.starRating);
        cout << "Comment: " << user.feedback << "\n\n";

        char updateChoice;
        cout << "Do you want to update your feedback? (y/n): ";
        cin >> updateChoice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (tolower(updateChoice) != 'y') {
            cout << "Returning to menu...\n";
            return;
        }
    }

    // Get new feedback
    cout << "\nPlease rate your experience with our service:\n";
    cout << "---------------------------------------------\n";
    cout << "\033[1;33m5 *****\033[0m - Excellent\n";   // Yellow stars
    cout << "\033[1;33m4 ****\033[0m-\033[1;30m-\033[0m - Very Good\n"; // Yellow stars and grey dashes
    cout << "\033[1;33m3 ***\033[0m--\033[1;30m--\033[0m - Good\n";
    cout << "\033[1;33m2 **\033[0m---\033[1;30m---\033[0m - Fair\n";
    cout << "\033[1;33m1 *\033[0m----\033[1;30m----\033[0m - Poor\n\n";

    // Input star rating with validation
    int stars = 0;
    while (true) {
        cout << "Enter your rating (1-5): ";
        if (cin >> stars && stars >= 1 && stars <= 5) {
            user.starRating = stars;
            cout << "\nYou selected: ";
            displayStars(stars);
            break;
        }
        else {
            cout << "Invalid input! Please enter a rating between 1 and 5.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }

    // Clear input buffer
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    // Get detailed feedback
    cout << "\nPlease share your experience (max 500 characters):\n";
    string feedback;
    getline(cin, feedback);

    // Truncate feedback if it's too long
    if (feedback.length() > 500) {
        feedback = feedback.substr(0, 500);
        cout << "Note: Feedback was truncated to 500 characters.\n";
    }

    user.feedback = feedback;

    // Display confirmation with the final rating and feedback
    cout << "\nThank you for your feedback!\n";
    cout << "-----------------------------\n";
    cout << "Your rating: ";
    displayStars(stars);
    cout << "Your comment: " << feedback << "\n";
    cout << "-----------------------------\n";
}


// Function to display star ratings
void displayStars(int rating) {
    const int maxStars = 5;

    cout << "Rating: ";
    for (int i = 1; i <= maxStars; i++) {
        if (i <= rating) {
            // Display yellow stars for the rating
            cout << "\033[1;33m*\033[0m";  // Yellow color for filled stars
        }
        else {
            // Display grey dashes for the remaining stars
            cout << "\033[1;90m-\033[0m";  // Grey color for empty stars
        }
    }
    cout << " (" << rating << "/" << maxStars << ")\n";
}


// Function to print the ASCII art birthday greeting
// Function to print the ASCII art birthday cake with candles and stars
void printBirthdayArt() {
    cout << "\n";
    cout << "\033[1;33m";  // Yellow for stars
    cout << "      *   *   *   *   *\n";
    cout << "      |   |   |   |   |\033[0m\n";  // Reset color
    cout << "\033[1;34m";  // Blue for the cake box
    cout << "      ________________\n";
    cout << "     |                |\n";
    cout << "     |     \033[1;35mHappy\033[1;34m      |\n"; // Magenta for "Happy"
    cout << "     |    \033[1;31mBirthday!\033[1;34m   |\n";  // Red for "Birthday!"
    cout << "     |________________|\033[0m\n";  // Reset color
    cout << "\033[1;32m";  // Green for the candles
    cout << "        |          |\n";
    cout << "        |          |\n";
    cout << "        |          |\033[0m\n";  // Reset color
    cout << "\n\033[1;36m   *** Enjoy Your Day! ***\033[0m\n";  // Cyan for the message
    cout << endl;
}


// Function to print the top and bottom borders of the box
void printBoxBorder() {
    cout << "+-------------------------------------------+" << endl;
}

// Function to print the welcome header
void printHeader() {
    cout << "|                                           |" << endl;
    cout << "|     Welcome to Birthday's Party Planner   |" << endl;
    cout << "|          Let's get started, Genius!       |" << endl;
    cout << "|                                           |" << endl;
}

// Function to print the horizontal divider
void printDivider() {
    cout << "+-------------------------------------------+" << endl;
    cout << "|                                           |" << endl;
}

// Function to print the menu options
void printMenu() {
    cout << "|              1. Register                  |" << endl;
    cout << "|              2. Login                     |" << endl;
    cout << "|              3. Staff Login               |" << endl;
    cout << "|              4. Exit                      |" << endl;
    cout << "|                                           |" << endl;
}

int main() {
    int choice;

    while (true) {
        system("cls"); // Clear screen for Windows.

        // Print UI
        printBirthdayArt();
        printBoxBorder();    // Top border
        printHeader();       // Welcome header
        printDivider();      // Horizontal divider
        printMenu();         // Menu options
        printBoxBorder();    // Bottom border

        // Prompt for user input
        cout << "\nChoose an option: ";

        // Input validation
        if (!(cin >> choice)) {
            cin.clear(); // Clear error state
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Ignore invalid input
            cout << "Invalid input! Please enter a number between 1 and 4.\n";
            cout << "\nPress Enter to continue...";
            cin.get(); // Pause
            continue; // Retry the loop
        }

        // Handle user input
        switch (choice) {
        case 1:
            registerUser();  // Call the Register User function
            break;
        case 2:
            loginUser();  // Call the Login User function
            break;
        case 3:
            staffLogin();  // Call the Staff Login function
            break;
        case 4:
            cout << "Exiting... Goodbye!\n";
            return 0; // Exit program
        default:
            cout << "Invalid choice. Please try again.\n";
        }

        // Pause before refreshing the screen  
        cout << "\nPress Enter to continue...";
        cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Clear buffer
        cin.get();
    }

    return 0;
}