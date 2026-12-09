
#include <iostream>
#include <cstdlib>
#include <string>


int main()
{
    std::string token{ std::getenv("TELEGRAM_BOT_TOKEN") };
    
    if (token.empty())
    {
        std::cerr << "Error: Telegram token not found!" << std::endl;
    }
    std::cout << "completed" << std::endl;
}