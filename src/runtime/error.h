#pragma once

#include <string>
#include <utility>

namespace envoi::run_time {

class RuntimeError {
public:

    enum class Error_Type {
        Argument, DivByZero, IndexOutOfB, InvalidControlFlow, MethodNotFound, Panic
    };

    RuntimeError(Error_Type k, std::string msg) : type_(k), message_(std::move(msg)) {}

    Error_Type type() const { 
        return type_; 
    }
    
    const std::string& message() const { 
        return message_; 
    }

    const char* label() const {
        switch (type_) {
            case Error_Type::Argument: 
                return "ArgumentError";

            case Error_Type::DivByZero: 

                return "DivisionByZero";
            case Error_Type::IndexOutOfB:
                return "IndexOutOfBounds";

            case Error_Type::InvalidControlFlow: 
                return "InvalidControlFlow";

            case Error_Type::MethodNotFound:     
                return "MethodNotFound";

            case Error_Type::Panic:              
                return "Panic";
        }
        return "Error";
    }

private:
    Error_Type type_;
    std::string message_;
};

[[noreturn]] inline void raise_argument(std::string message){ 
    throw RuntimeError(RuntimeError::Error_Type::Argument, std::move(message)); 
}

[[noreturn]] inline void raise_div_zero(std::string message){ 
    throw RuntimeError(RuntimeError::Error_Type::DivByZero, std::move(message)); 
}

[[noreturn]] inline void raise_index_oob(std::string message){ 
    throw RuntimeError(RuntimeError::Error_Type::IndexOutOfB, std::move(message)); 
}

[[noreturn]] inline void raise_invalid_cf(std::string message){ 
    throw RuntimeError(RuntimeError::Error_Type::InvalidControlFlow, std::move(message)); 

}
[[noreturn]] inline void raise_no_method(std::string message){ 
    throw RuntimeError(RuntimeError::Error_Type::MethodNotFound, std::move(message)); 

}

[[noreturn]] inline void raise_panic(std::string message){ 
    throw RuntimeError(RuntimeError::Error_Type::Panic, std::move(message)); 
}


}
