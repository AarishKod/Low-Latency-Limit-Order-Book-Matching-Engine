#include <iostream>
#include <sstream>
#include <string>

#include <lob/types.hpp>
#include <lob/order_book.hpp>



int main() {
    std::string line;
    std::cout  << "Type 'HELP' for help, 'QUIT' to exit the REPL";

    std::string cmd;
    std::string sideStr;
    Price price;
    Order::quantity qty;

    while (true) {
        std::cout << ">";
        // std::getline reades characters from a input stream until a newline is reached
        // what im basicallu doing is putting that full command in the command variable
        if (!std::getline(std::cin, command)) {
            break;
        }
        if (in >> cmd >> side >> price >> qty) {
            
        }
    }
}