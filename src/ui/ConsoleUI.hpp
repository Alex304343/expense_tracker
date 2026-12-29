#include <iostream>

class ConsoleUI {
   public:
    explicit ConsoleUI(std::ostream& out = std::cout,
                       std::istream& in = std::cin)
            : in_(in), out_(out_) {};

    ~ConsoleUI() = default;

    ConsoleUI(const ConsoleUI&) = default;

    ConsoleUI& operator=(const ConsoleUI&) = delete;

    ConsoleUI(ConsoleUI&&) noexcept = default;

    ConsoleUI& operator=(ConsoleUI&&) = delete;

    void run();

   private:
    std::ostream& out_;
    std::istream& in_;
};
