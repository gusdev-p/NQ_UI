//
// Created by gustavo on 19/12/2026.
//

#ifndef NQ_APP_RETURN_TYPES_HPP
#define NQ_APP_RETURN_TYPES_HPP
#include <string>
#include <vector>

// if this guy here didn't exist I probably will be fucked up.
// Note: This day I was REALLY mad. So sorry for the next commentaries.


// yes, an entire namespace for this mf
namespace NQ_RETURN {
    enum RETURN_TYPE { // yes, only these, fewer types = more nights I can sleep.
        STRING,         // std::string
        STRING_LIST,    // std::vector<std::string>
        NUMBER,         // int
        NUMBER_LIST,    // std::vector<int>
        BOOLEAN,        // bool
        BOOLEAN_LIST,   // std::vector<bool>
    };

    // template(as a class, because a real template is a shit)
    class ReturnType {
    public:
        ReturnType(RETURN_TYPE type) : type(type) {}
        virtual ~ReturnType() = default;
        RETURN_TYPE get_type() const { return type; }
        // should have a variable for the value ;)
    private:
        RETURN_TYPE type;
    };

    // #######################
    // ## THE RETURN TYPES! ##
    // ####################### I want to cry 😭

    class StringReturnType : public ReturnType {
    public:
        StringReturnType() : ReturnType(RETURN_TYPE::STRING) {}
        std::string value;
    };

    class StringListReturnType : public ReturnType {
    public:
        StringListReturnType() : ReturnType(RETURN_TYPE::STRING_LIST) {}
        std::vector<std::string> values;
    };

    class NumberReturnType : public ReturnType {
    public:
        NumberReturnType() : ReturnType(RETURN_TYPE::NUMBER), value(0) {}
        int value;
    };

    class NumberListReturnType : public ReturnType {
    public:
        NumberListReturnType() : ReturnType(RETURN_TYPE::NUMBER_LIST) {}
        std::vector<int> values;
    };

    class BooleanReturnType : public ReturnType {
    public:
        BooleanReturnType() : ReturnType(RETURN_TYPE::BOOLEAN), value(true) {}
        bool value;
    };

    class BooleanListReturnType : public ReturnType {
    public:
        BooleanListReturnType() : ReturnType(RETURN_TYPE::BOOLEAN_LIST) {}
        std::vector<bool> values;
    };

}

#endif //NQ_APP_RETURN_TYPES_HPP
