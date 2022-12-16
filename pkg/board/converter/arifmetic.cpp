#include "arifmetic.h"
#include <iostream>
#include "Stack.h"
#include <cstring>
#include "Poco/StringTokenizer.h"

using namespace std;
using namespace Poco;

namespace xbrother
{
    namespace convert
    {
        Arifmetic::Arifmetic() : str("")
        {
        }

        Arifmetic::Arifmetic(const char *user_str)
        {
            str = user_str;
            DeleteSpace();
        }

        Arifmetic::~Arifmetic()
        {
        }

        int Arifmetic::GetLength()
        {
            return str.size();
        }

        void Arifmetic::DeleteSpace()
        {
            StringTokenizer st(str, " ");
            string result = "";
            StringTokenizer::Iterator it = st.begin();
            while (it != st.end())
            {
                if (*it != "")
                {
                    result += *it;
                }
                it++;
            }
            str = result;
        }

        bool Arifmetic::CheckforCorrect()
        {
            if (str[0] == '/' || str[0] == '*' || str[0] == '>' || str[0] == '<' || str[0] == '=' || str[0] == '^' || str[0] == ')')
            {

                return false;
            }
            for (int i = 0; i < GetLength(); ++i)
            {
                if (str[i] < '(' || str[i] > '?' && str[i] != '^')
                {
                    return false;
                }
            }
            return true;
        }

        void Arifmetic::NegativeNumber(int i, Stack<char> &operators, Stack<double> &operands)
        {
            operands.Push(0);
            operators.Push(str[i]);
        }

        int Arifmetic::GetPriority(const char &oper)
        {
            switch (oper)
            {
            case '^':
                return 4;
            case '*':
                return 3;
            case '>':
                return 2;
            case '<':
                return 2;
            case '=':
                return 2;
            case '/':
                return 3;
            case '-':
                return 2;
            case '+':
                return 2;
            case '(':
                return 1;
            case ')':
                return 0;
            default:
                return 10;
            }
        }

        void Arifmetic::Calculate(Stack<char> &operators, Stack<double> &operands)
        {
            double one = operands.Pop();
            double two = operands.Pop();
            double result;
            switch (operators.Pop())
            {
            case '+':
                result = two + one;
                break;
            case '-':
                result = two - one;
                break;
            case '*':
                result = two * one;
                break;
            case '/':
                result = two / one;
                break;
            case '^':
                result = 1;
                if (one != 0)
                {
                    for (int j = 0; j < one; j++)
                        result *= two;
                }
                break;
            case '>':
                if (two > one)
                {
                    result = 1;
                }
                else
                {
                    result = 0;
                }

                break;
            case '<':
                if (two < one)
                {
                    result = 1;
                }
                else
                {
                    result = 0;
                }

                break;
            case '=':
                if (two == one)
                {
                    result = 1;
                }
                else
                {
                    result = 0;
                }

                break;
            }
            operands.Push(result);
        }

        bool Arifmetic::NumberforExponentiation(int &i, Stack<char> &operators, Stack<double> &operands)
        {
            double value = atof(&str[i]);
            while (i + 1 < str.size() && str[i + 1] != '+' && str[i + 1] != '-' && str[i + 1] != '/' && str[i + 1] != '*' && str[i + 1] != '>' && str[i + 1] != '<' && str[i + 1] != '=' && str[i + 1] != ')')
            {
                i++;
                if (str[i] == '.' || str[i] == ',')
                {
                    return false;
                }
            }
            operands.Push(value);
            return true;
        }

        bool Arifmetic::Divisionby0(Stack<char> &operators, Stack<double> &operands)
        {
            if (operands.Peek() == 0 && operators.Peek() == '/')
            {
                return false;
            }
            if (operators.Peek() != '(')
            {
                Calculate(operators, operands);
                return true;
            }
            return false;
        }

        void Arifmetic::DeterminationNumber(int &i, Stack<char> &operators, Stack<double> &operands)
        {
            double value = atof(&str[i]);
            while (i + 1 < str.size() && str[i + 1] != '+' && str[i + 1] != '-' && str[i + 1] != '/' &&
                   str[i + 1] != '*' &&
                   str[i + 1] != '>' &&
                   str[i + 1] != '<' &&
                   str[i + 1] != '=' && str[i + 1] && str[i + 1] != '^' && str[i + 1] != ')')
            {
                i++;
                if (str[i] == '.')
                {
                    do
                    {
                        i++;
                    } while (i + 1 < str.size() && str[i + 1] != '+' && str[i + 1] != '-' && str[i + 1] != '/' &&
                             str[i + 1] != '*' &&
                             str[i + 1] != '>' &&
                             str[i + 1] != '<' &&
                             str[i + 1] != '=' && str[i + 1] != '^' && str[i + 1] != ')');
                }
            }
            operands.Push(value);
        }

        char &Arifmetic::operator[](const int index)
        {
            if (index < GetLength())
            {
                return str[index];
            }
            throw InvalidArgumentException("arifmetic index fail");
        }

        bool Arifmetic::Whiledontmeet(Stack<char> &operators, Stack<double> &operands)
        {
            while (operators.Peek() != '(' && operators.GetSize() != 0)
            {
                Divisionby0(operators, operands);
            }
            if (operators.GetSize() == 0)
            {
                return false;
            }
            else
            {
                operators.Pop();
            }
            return true;
        }

        bool Arifmetic::WorkwithStack()
        {
            for (int i = 0; i < GetLength(); i++)
            {
                if (str[i] == '-' && i == 0 || str[i] == '-' && str[i - 1] == '(')
                {
                    NegativeNumber(i, operators, operands);
                    continue;
                }
                if (str[i] == '^')
                {
                    operators.Push(str[i]);
                    i++;
                    if (!NumberforExponentiation(i, operators, operands))
                    {
                        return false;
                    }
                    Calculate(operators, operands);
                }
                else if (str[i] == '+' || str[i] == '-' || str[i] == '/' || str[i] == '*' || str[i] == '>' || str[i] == '<' || str[i] == '=' && str[i] != '\0')
                {
                    if (operands.GetSize() > 1 && GetPriority(operators.Peek()) >= GetPriority(str[i]))
                    {
                        if (!Divisionby0(operators, operands))
                        {
                            return false;
                        }
                        else
                        {
                            i--;
                            continue;
                        }
                    }
                    operators.Push(str[i]);
                    continue;
                }
                else if (str[i] == '(')
                {
                    operators.Push(str[i]);
                    continue;
                }
                else if (str[i] != '\0' && str[i] != '+' && str[i] != '-' && str[i] != '/' && str[i] != '*' && str[i] != '>' && str[i] != '<' && str[i] != '=' && str[i] != '^' && str[i] != ')' && str[i] != '(')
                {
                    DeterminationNumber(i, operators, operands);
                }

                while (str[i + 1] == ')')
                {
                    if (!Whiledontmeet(operators, operands))
                    {
                        return false;
                    }
                    i++;
                }
            }
            if (!CheckLastOperation())
            {
                return false;
            }
            return true;
        }

        double Arifmetic::Result()
        {
            if (operators.GetSize() > 0)
            {
                return 0;
            }
            else if (operators.GetSize() == 0 && operands.GetSize() == 1)
            {
                return operands.Pop();
            }
        }

        bool Arifmetic::CheckLastOperation()
        {
            while (operands.GetSize() > 1)
            {
                if (!Divisionby0(operators, operands))
                {
                    return false;
                }
            }
            return true;
        }
    }
}
