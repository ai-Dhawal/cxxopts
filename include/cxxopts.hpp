#include <stdexcept>
/*

Copyright (c) 2014-2022 Jarryd Beck

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

*/

// vim: ts=2:sw=2:expandtab

#ifndef CXXOPTS_HPP_INCLUDED
#define CXXOPTS_HPP_INCLUDED

#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <limits>
#include <initializer_list>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include <algorithm>
#include <locale>

#ifdef CXXOPTS_NO_EXCEPTIONS
#include <iostream>
#endif

#if defined(__GNUC__) && !defined(__clang__)
#  if (__GNUC__ * 10 + __GNUC_MINOR__) < 49
#    define CXXOPTS_NO_REGEX true
#  endif
#endif
#if defined(_MSC_VER) && !defined(__clang__)
#define CXXOPTS_LINKONCE_CONST	__declspec(selectany) extern
#define CXXOPTS_LINKONCE		__declspec(selectany) extern
#else
#define CXXOPTS_LINKONCE_CONST
#define CXXOPTS_LINKONCE
#endif

#ifndef CXXOPTS_NO_REGEX
#  include <regex>
#endif  // CXXOPTS_NO_REGEX

// Nonstandard before C++17, which is coincidentally what we also need for <optional>
#ifdef __has_include
#  if __has_include(<optional>)
#    include <optional>
#    ifdef __cpp_lib_optional
#      define CXXOPTS_HAS_OPTIONAL
#    endif
#  endif
#  if __has_include(<filesystem>)
#    include <filesystem>
#    ifdef __cpp_lib_filesystem
#      define CXXOPTS_HAS_FILESYSTEM
#    endif
#  endif
#endif

#define CXXOPTS_FALLTHROUGH
#ifdef __has_cpp_attribute
  #if __has_cpp_attribute(fallthrough)
    #undef CXXOPTS_FALLTHROUGH
    #define CXXOPTS_FALLTHROUGH [[fallthrough]]
  #endif
#endif

#if __cplusplus >= 201603L
#define CXXOPTS_NODISCARD [[nodiscard]]
#else
#define CXXOPTS_NODISCARD
#endif

#ifndef CXXOPTS_VECTOR_DELIMITER
#define CXXOPTS_VECTOR_DELIMITER ','
#endif

#define CXXOPTS__VERSION_MAJOR 3
#define CXXOPTS__VERSION_MINOR 3
#define CXXOPTS__VERSION_PATCH 1

#if (__GNUC__ < 10 || (__GNUC__ == 10 && __GNUC_MINOR__ < 1)) && __GNUC__ >= 6
  #define CXXOPTS_NULL_DEREF_IGNORE
#endif

#if defined(__GNUC__)
#define DO_PRAGMA(x) _Pragma(#x)
#define CXXOPTS_DIAGNOSTIC_PUSH DO_PRAGMA(GCC diagnostic push)
#define CXXOPTS_DIAGNOSTIC_POP DO_PRAGMA(GCC diagnostic pop)
#define CXXOPTS_IGNORE_WARNING(x) DO_PRAGMA(GCC diagnostic ignored x)
#else
// define other compilers here if needed
#define CXXOPTS_DIAGNOSTIC_PUSH
#define CXXOPTS_DIAGNOSTIC_POP
#define CXXOPTS_IGNORE_WARNING(x)
#endif

#ifdef CXXOPTS_NO_RTTI
#define CXXOPTS_RTTI_CAST static_cast
#else
#define CXXOPTS_RTTI_CAST dynamic_cast
#endif

namespace cxxopts {
static constexpr struct {
  uint8_t major, minor, patch;
} version = {
  CXXOPTS__VERSION_MAJOR,
  CXXOPTS__VERSION_MINOR,
  CXXOPTS__VERSION_PATCH
};
} // namespace cxxopts

//when we ask cxxopts to use Unicode, help strings are processed using ICU,
//which results in the correct lengths being computed for strings when they
//are formatted for the help output
//it is necessary to make sure that <unicode/unistr.h> can be found by the
//compiler, and that icu-uc is linked in to the binary.

#ifdef CXXOPTS_USE_UNICODE
#include <unicode/unistr.h>

namespace cxxopts {

using String = icu::UnicodeString;

inline
String
toLocalString(std::string s)
{
  return icu::UnicodeString::fromUTF8(std::move(s));
}

// GNU GCC with -Weffc++ will issue a warning regarding the upcoming class, we want to silence it:
// warning: base class 'class std::enable_shared_from_this<cxxopts::Value>' has accessible non-virtual destructor
CXXOPTS_DIAGNOSTIC_PUSH
CXXOPTS_IGNORE_WARNING("-Wnon-virtual-dtor")
// This will be ignored under other compilers like LLVM clang.
class UnicodeStringIterator
{
  public:

  using iterator_category = std::forward_iterator_tag;
  using value_type = int32_t;
  using difference_type = std::ptrdiff_t;
  using pointer = value_type*;
  using reference = value_type&;

  UnicodeStringIterator(const icu::UnicodeString* string, int32_t pos)
  : s(string)
  , i(pos)
  {
  }

  value_type
  operator*() const
  {
    return s->char32At(i);
  }

  bool
  operator==(const UnicodeStringIterator& rhs) const
  {
    return s == rhs.s && i == rhs.i;
  }

  bool
  operator!=(const UnicodeStringIterator& rhs) const
  {
    return !(*this == rhs);
  }

  UnicodeStringIterator&
  operator++()
  {
    ++i;
    return *this;
  }

  UnicodeStringIterator
  operator+(int32_t v)
  {
    return UnicodeStringIterator(s, i + v);
  }

  private:
  const icu::UnicodeString* s;
  int32_t i;
};
CXXOPTS_DIAGNOSTIC_POP

inline
String&
stringAppend(String&s, String a)
{
  return s.append(std::move(a));
}

inline
String&
stringAppend(String& s, std::size_t n, UChar32 c)
{
  for (std::size_t i = 0; i != n; ++i)
  {
    s.append(c);
  }

  return s;
}

template <typename Iterator>
String&
stringAppend(String& s, Iterator begin, Iterator end)
{
  while (begin != end)
  {
    s.append(*begin);
    ++begin;
  }

  return s;
}

inline
size_t
stringLength(const String& s)
{
  return static_cast<size_t>(s.length());
}

inline
std::string
toUTF8String(const String& s)
{
  std::string result;
  s.toUTF8String(result);

  return result;
}

inline
bool
empty(const String& s)
{
  return s.isEmpty();
}

} // namespace cxxopts

namespace std {

inline
cxxopts::UnicodeStringIterator
begin(const icu::UnicodeString& s)
{
  return cxxopts::UnicodeStringIterator(&s, 0);
}

inline
cxxopts::UnicodeStringIterator
end(const icu::UnicodeString& s)
{
  return cxxopts::UnicodeStringIterator(&s, s.length());
}

} // namespace std

//ifdef CXXOPTS_USE_UNICODE
#else

namespace cxxopts {

using String = std::string;

template <typename T>
T
toLocalString(T&& t)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
std::size_t
stringLength(const String& s)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
String&
stringAppend(String&s, const String& a)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
String&
stringAppend(String& s, std::size_t n, char c)
{
    throw std::runtime_error("STUB: not implemented");
}

template <typename Iterator>
String&
stringAppend(String& s, Iterator begin, Iterator end)
{
    throw std::runtime_error("STUB: not implemented");
}

template <typename T>
std::string
toUTF8String(T&& t)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
bool
empty(const std::string& s)
{
    throw std::runtime_error("STUB: not implemented");
}

} // namespace cxxopts

//ifdef CXXOPTS_USE_UNICODE
#endif

namespace cxxopts {

namespace {
CXXOPTS_LINKONCE_CONST std::string LQUOTE("\'");
CXXOPTS_LINKONCE_CONST std::string RQUOTE("\'");
} // namespace

// GNU GCC with -Weffc++ will issue a warning regarding the upcoming class, we
// want to silence it: warning: base class 'class
// std::enable_shared_from_this<cxxopts::Value>' has accessible non-virtual
// destructor This will be ignored under other compilers like LLVM clang.
CXXOPTS_DIAGNOSTIC_PUSH
CXXOPTS_IGNORE_WARNING("-Wnon-virtual-dtor")

enum class ImplicitArgPolicy {
  Disabled,
  Enabled
};

enum class PositionalMode {
  Replace,
  Append
};

// some older versions of GCC warn under this warning
CXXOPTS_IGNORE_WARNING("-Weffc++")
class Value : public std::enable_shared_from_this<Value>
{
  public:

  virtual ~Value() = default;

  virtual
  std::shared_ptr<Value>
  clone() const = 0;

  virtual void
  add(const std::string& text) const = 0;

  virtual void
  parse(const std::string& text) const = 0;

  virtual void
  parse() const = 0;

  virtual bool
  has_default() const = 0;

  virtual bool
  is_container() const = 0;

  virtual bool
  has_implicit() const = 0;

  virtual bool
  has_disabled_args() const = 0;

  virtual std::string
  get_default_value() const = 0;

  virtual std::string
  get_implicit_value() const = 0;

  virtual std::shared_ptr<Value>
  default_value(const std::string& value) = 0;

  virtual std::shared_ptr<Value>
  implicit_value(const std::string& value, ImplicitArgPolicy arg_policy = ImplicitArgPolicy::Enabled) = 0;

  virtual std::shared_ptr<Value>
  no_implicit_value() = 0;

  virtual bool
  is_boolean() const = 0;
};

CXXOPTS_DIAGNOSTIC_POP

namespace exceptions {

class exception : public std::exception
{
  public:
  explicit exception(std::string  message)
  : m_message(std::move(message))
  {
    throw std::runtime_error("STUB: not implemented");
}

  CXXOPTS_NODISCARD
  const char*
  what() const noexcept override
  {
    abort();
}

  private:
  std::string m_message;
};

class specification : public exception
{
  public:

  explicit specification(const std::string& message)
  : exception(message)
  {
    throw std::runtime_error("STUB: not implemented");
}
};

class parsing : public exception
{
  public:
  explicit parsing(const std::string& message)
  : exception(message)
  {
    throw std::runtime_error("STUB: not implemented");
}
};

class option_already_exists : public specification
{
  public:
  explicit option_already_exists(const std::string& option)
  : specification("Option " + LQUOTE + option + RQUOTE + " already exists")
  {
    throw std::runtime_error("STUB: not implemented");
}
};

class invalid_option_format : public specification
{
  public:
  explicit invalid_option_format(const std::string& format)
  : specification("Invalid option format " + LQUOTE + format + RQUOTE)
  {
    throw std::runtime_error("STUB: not implemented");
}
};

class invalid_option_syntax : public parsing {
  public:
  explicit invalid_option_syntax(const std::string& text)
  : parsing("Argument " + LQUOTE + text + RQUOTE +
            " starts with a - but has incorrect syntax")
  {
    throw std::runtime_error("STUB: not implemented");
}
};

class specified_disabled_args : public parsing {
  public:
  explicit specified_disabled_args(const std::string& text)
  : parsing("Option " + LQUOTE + text + RQUOTE +
            " has disabled_args but argument was specified")
  {
    throw std::runtime_error("STUB: not implemented");
}
};

class no_such_option : public parsing
{
  public:
  explicit no_such_option(const std::string& option)
  : parsing("Option " + LQUOTE + option + RQUOTE + " does not exist")
  {
    throw std::runtime_error("STUB: not implemented");
}
};

class missing_argument : public parsing
{
  public:
  explicit missing_argument(const std::string& option)
  : parsing(
      "Option " + LQUOTE + option + RQUOTE + " is missing an argument"
    )
  {
    throw std::runtime_error("STUB: not implemented");
}
};

class option_requires_argument : public parsing
{
  public:
  explicit option_requires_argument(const std::string& option)
  : parsing(
      "Option " + LQUOTE + option + RQUOTE + " requires an argument"
    )
  {
    throw std::runtime_error("STUB: not implemented");
}
};

class gratuitous_argument_for_option : public parsing
{
  public:
  gratuitous_argument_for_option
  (
    const std::string& option,
    const std::string& arg
  )
  : parsing(
      "Option " + LQUOTE + option + RQUOTE +
      " does not take an argument, but argument " +
      LQUOTE + arg + RQUOTE + " given"
    )
  {
    throw std::runtime_error("STUB: not implemented");
}
};

class requested_option_not_present : public parsing
{
  public:
  explicit requested_option_not_present(const std::string& option)
  : parsing("Option " + LQUOTE + option + RQUOTE + " not present")
  {
    throw std::runtime_error("STUB: not implemented");
}
};

class option_has_no_value : public exception
{
  public:
  explicit option_has_no_value(const std::string& option)
  : exception(
      !option.empty() ?
      ("Option " + LQUOTE + option + RQUOTE + " has no value") :
      "Option has no value")
  {
    throw std::runtime_error("STUB: not implemented");
}
};

class incorrect_argument_type : public parsing
{
  public:
  explicit incorrect_argument_type
  (
    const std::string& arg
  )
  : parsing(
      "Argument " + LQUOTE + arg + RQUOTE + " failed to parse"
    )
  {
    throw std::runtime_error("STUB: not implemented");
}
};

} // namespace exceptions


template <typename T>
void throw_or_mimic(const std::string& text)
{
    throw std::runtime_error("STUB: not implemented");
}

using OptionNames = std::vector<std::string>;

namespace values {

namespace parser_tool {

struct IntegerDesc
{
  std::string negative = "";
  std::string base     = "";
  std::string value    = "";
};
struct ArguDesc {
  std::string arg_name  = "";
  bool        grouping  = false;
  bool        set_value = false;
  std::string value     = "";
};

#ifdef CXXOPTS_NO_REGEX
inline IntegerDesc SplitInteger(const std::string &text)
{
  if (text.empty())
  {
    throw_or_mimic<exceptions::incorrect_argument_type>(text);
  }
  IntegerDesc desc;
  const char *pdata = text.c_str();
  if (*pdata == '-')
  {
    pdata += 1;
    desc.negative = "-";
  }
  if (strncmp(pdata, "0x", 2) == 0)
  {
    pdata += 2;
    desc.base = "0x";
  }
  if (*pdata != '\0')
  {
    desc.value = std::string(pdata);
  }
  else
  {
    throw_or_mimic<exceptions::incorrect_argument_type>(text);
  }
  return desc;
}

inline bool IsTrueText(const std::string &text)
{
  const char *pdata = text.c_str();
  if (*pdata == 't' || *pdata == 'T')
  {
    pdata += 1;
    if (strncmp(pdata, "rue\0", 4) == 0)
    {
      return true;
    }
  }
  else if (strncmp(pdata, "1\0", 2) == 0)
  {
    return true;
  }
  return false;
}

inline bool IsFalseText(const std::string &text)
{
  const char *pdata = text.c_str();
  if (*pdata == 'f' || *pdata == 'F')
  {
    pdata += 1;
    if (strncmp(pdata, "alse\0", 5) == 0)
    {
      return true;
    }
  }
  else if (strncmp(pdata, "0\0", 2) == 0)
  {
    return true;
  }
  return false;
}

static inline bool valid_option_later_char(char c)
{
  return c!='=' && c!=',' && !std::isspace(c, std::locale::classic()) && !std::iscntrl(c, std::locale::classic());
}

static inline bool valid_option_first_char(char c)
{
  return c != '-' && valid_option_later_char(c);
}

inline OptionNames split_option_names(const std::string &text)
{
  OptionNames split_names;

  std::string::size_type token_start_pos = 0;
  auto length = text.length();

  if (length == 0)
  {
    throw_or_mimic<exceptions::invalid_option_format>(text);
  }

  while (token_start_pos < length) {
    const auto &npos = std::string::npos;
    auto next_non_space_pos = text.find_first_not_of(' ', token_start_pos);
    if (next_non_space_pos == npos) {
      throw_or_mimic<exceptions::invalid_option_format>(text);
    }
    token_start_pos = next_non_space_pos;
    auto next_delimiter_pos = text.find(',', token_start_pos);

    if (next_delimiter_pos == npos) {
      next_delimiter_pos = length;
    }
    else if (next_delimiter_pos == token_start_pos) {
      throw_or_mimic<exceptions::invalid_option_format>(text);
    }
    else if(next_delimiter_pos == length-1) {
      // delimter at the end. ex : "a,ab,"
      throw_or_mimic<exceptions::invalid_option_format>(text);
    }
    auto token_length = next_delimiter_pos - token_start_pos;
    {
      if(!valid_option_first_char(text[token_start_pos])){
        throw_or_mimic<exceptions::invalid_option_format>(text);
      }
      for(size_t i=token_start_pos+1; i<next_delimiter_pos; ++i){
        if(!valid_option_later_char(text[i])) {
          throw_or_mimic<exceptions::invalid_option_format>(text);
        }
      }
    }
    split_names.emplace_back(text.substr(token_start_pos, token_length));
    token_start_pos = next_delimiter_pos + 1;
  }
  return split_names;
}

inline ArguDesc ParseArgument(const char *arg, bool &matched)
{
  ArguDesc argu_desc;
  const char *pdata = arg;
  matched = false;
  if (strncmp(pdata, "--", 2) == 0)
  {
    pdata += 2;
    if (valid_option_first_char(*pdata))
    {
      argu_desc.arg_name.push_back(*pdata);
      pdata += 1;
      while (valid_option_later_char(*pdata))
      {
        argu_desc.arg_name.push_back(*pdata);
        pdata += 1;
      }
      if (argu_desc.arg_name.length() > 1)
      {
        if (*pdata == '=')
        {
          argu_desc.set_value = true;
          pdata += 1;
          if (*pdata != '\0')
          {
            argu_desc.value = std::string(pdata);
          }
          matched = true;
        }
        else if (*pdata == '\0')
        {
          matched = true;
        }
      }
    }
  }
  else if (strncmp(pdata, "-", 1) == 0)
  {
    pdata += 1;
    if(valid_option_first_char(*pdata)) {
      // If we have '=' right after first alnum, its a match.
      if(*(pdata+1) == '=') {
        argu_desc.arg_name.push_back(*pdata);
        argu_desc.set_value = true;
        argu_desc.value = std::string(pdata+2);
      }
      else{
        argu_desc.arg_name = std::string(pdata);
      }
      argu_desc.grouping = true;
      matched = true;
    }
  }
  return argu_desc;
}

#else  // CXXOPTS_NO_REGEX

namespace {

#define CXXOPTS_RE_NAME_START "[^-=,[:space:][:cntrl:]]"
#define CXXOPTS_RE_NAME_CHAR "[^=,[:space:][:cntrl:]]"
#define CXXOPTS_RE_NAME CXXOPTS_RE_NAME_START CXXOPTS_RE_NAME_CHAR "*"
#define CXXOPTS_RE_LONG_NAME CXXOPTS_RE_NAME_START CXXOPTS_RE_NAME_CHAR "+"
#define CXXOPTS_RE_SHORT_NAME CXXOPTS_RE_NAME_START

CXXOPTS_LINKONCE
const char* const integer_pattern =
  "(-)?(0x)?([0-9a-zA-Z]+)|((0x)?0)";
CXXOPTS_LINKONCE
const char* const truthy_pattern =
  "(t|T)(rue)?|1";
CXXOPTS_LINKONCE
const char* const falsy_pattern =
  "(f|F)(alse)?|0";
CXXOPTS_LINKONCE
const char* const option_pattern =
  "--(" CXXOPTS_RE_LONG_NAME ")(=(.*))?|-(" CXXOPTS_RE_SHORT_NAME ")((=(.*))|(.*))";
// <-------Long Option--------------->  <-------------Short Option--------------->
// Groups :
//   <---------1--------------><--2-->   <-----------4-------------><-----5------>
//                               <-3>                                <--6--> <-8>
//                                                                         <-7>
const int LONG_NAME_IDX=1;
const int LONG_MATCH_IDX=2;
const int LONG_MATCH_VALUE_IDX=3;
const int SHORT_NAME_IDX=4;
const int SHORT_MATCH_IDX=6;
const int SHORT_MATCH_VALUE_IDX=7;
const int SHORT_GROUPING_IDX=8;

CXXOPTS_LINKONCE
const char* const option_specifier_pattern =
  "(" CXXOPTS_RE_NAME ")(,[ ]*" CXXOPTS_RE_NAME ")*";
CXXOPTS_LINKONCE
const char* const option_specifier_separator_pattern = ", *";

#undef CXXOPTS_RE_NAME_START
#undef CXXOPTS_RE_NAME_CHAR
#undef CXXOPTS_RE_NAME
#undef CXXOPTS_RE_LONG_NAME
#undef CXXOPTS_RE_SHORT_NAME

} // namespace

inline IntegerDesc SplitInteger(const std::string &text)
{
    throw std::runtime_error("STUB: not implemented");
}

inline bool IsTrueText(const std::string &text)
{
    throw std::runtime_error("STUB: not implemented");
}

inline bool IsFalseText(const std::string &text)
{
    throw std::runtime_error("STUB: not implemented");
}

// Gets the option names specified via a single, comma-separated string,
// and returns the separate, space-discarded, non-empty names
// (without considering which or how many are single-character)
inline OptionNames split_option_names(const std::string &text)
{
    throw std::runtime_error("STUB: not implemented");
}

inline ArguDesc ParseArgument(const char *arg, bool &matched)
{
    throw std::runtime_error("STUB: not implemented");
}

#endif  // CXXOPTS_NO_REGEX
#undef CXXOPTS_NO_REGEX
} // namespace parser_tool

namespace detail {

template <typename T, bool B>
struct SignedCheck;

template <typename T>
struct SignedCheck<T, true>
{
  template <typename U>
  void
  operator()(bool negative, U u, const std::string& text)
  {
    throw std::runtime_error("STUB: not implemented");
}
};

template <typename T>
struct SignedCheck<T, false>
{
  template <typename U>
  void
  operator()(bool, U, const std::string&) const {
    throw std::runtime_error("STUB: not implemented");
}
};

template <typename T, typename U>
void
check_signed_range(bool negative, U value, const std::string& text)
{
    throw std::runtime_error("STUB: not implemented");
}

template <typename T>
void
floating_point_parser(const std::string& text, T& value, T (*parser)(const char*, char**))
{
    throw std::runtime_error("STUB: not implemented");
}

} // namespace detail

template <typename R, typename T>
void
checked_negate(R& r, T&& t, const std::string&, std::true_type)
{
    throw std::runtime_error("STUB: not implemented");
}

template <typename R, typename T>
void
checked_negate(R&, T&&, const std::string& text, std::false_type)
{
    throw std::runtime_error("STUB: not implemented");
}

template <typename T>
void
integer_parser(const std::string& text, T& value)
{
    throw std::runtime_error("STUB: not implemented");
}

template <typename T>
void stringstream_parser(const std::string& text, T& value)
{
    throw std::runtime_error("STUB: not implemented");
}

template <typename T,
         typename std::enable_if<std::is_integral<T>::value>::type* = nullptr
         >
void parse_value(const std::string& text, T& value)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
parse_value(const std::string& text, bool& value)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
parse_value(const std::string& text, std::string& value)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
parse_value(const std::string& text, float& value)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
parse_value(const std::string& text, double& value)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
parse_value(const std::string& text, long double& value)
{
    throw std::runtime_error("STUB: not implemented");
}

// The fallback parser. It uses the stringstream parser to parse all types
// that have not been overloaded explicitly.  It has to be placed in the
// source code before all other more specialized templates.
template <typename T,
         typename std::enable_if<!std::is_integral<T>::value>::type* = nullptr
         >
void
parse_value(const std::string& text, T& value) {
    throw std::runtime_error("STUB: not implemented");
}

#ifdef CXXOPTS_HAS_OPTIONAL
template <typename T>
void
parse_value(const std::string& text, std::optional<T>& value)
{
    throw std::runtime_error("STUB: not implemented");
}
#endif

#ifdef CXXOPTS_HAS_FILESYSTEM
inline
void
parse_value(const std::string& text, std::filesystem::path& value)
{
    throw std::runtime_error("STUB: not implemented");
}
#endif

inline
void parse_value(const std::string& text, char& c)
{
    throw std::runtime_error("STUB: not implemented");
}

template<typename T> void add_value(const std::string& text, std::vector<T>& value);

template <typename T>
void
parse_value(const std::string& text, std::vector<T>& value)
{
    throw std::runtime_error("STUB: not implemented");
}

template <typename T>
void
add_value(const std::string& text, T& value)
{
    throw std::runtime_error("STUB: not implemented");
}

template <typename T>
void
add_value(const std::string& text, std::vector<T>& value)
{
    throw std::runtime_error("STUB: not implemented");
}

template <typename T>
struct type_is_container
{
  static constexpr bool value = false;
};

template <typename T>
struct type_is_container<std::vector<T>>
{
  static constexpr bool value = true;
};

template <typename T>
class abstract_value : public Value
{
  using Self = abstract_value<T>;

  public:
  abstract_value()
  : m_result(std::make_shared<T>())
  , m_store(m_result.get())
  {
    throw std::runtime_error("STUB: not implemented");
}

  explicit abstract_value(T* t)
  : m_store(t)
  {
    throw std::runtime_error("STUB: not implemented");
}

  ~abstract_value() override = default;

  abstract_value& operator=(const abstract_value&) = default;

  abstract_value(const abstract_value& rhs)
  {
    throw std::runtime_error("STUB: not implemented");
}

  void
  add(const std::string& text) const override
  {
    throw std::runtime_error("STUB: not implemented");
}

  void
  parse(const std::string& text) const override
  {
    throw std::runtime_error("STUB: not implemented");
}

  bool
  is_container() const override
  {
    throw std::runtime_error("STUB: not implemented");
}

  void
  parse() const override
  {
    throw std::runtime_error("STUB: not implemented");
}

  bool
  has_default() const override
  {
    throw std::runtime_error("STUB: not implemented");
}

  bool
  has_implicit() const override
  {
    throw std::runtime_error("STUB: not implemented");
}

  bool
  has_disabled_args() const override
  {
    throw std::runtime_error("STUB: not implemented");
}

  std::shared_ptr<Value>
  default_value(const std::string& value) override
  {
    throw std::runtime_error("STUB: not implemented");
}

  std::shared_ptr<Value>
  implicit_value(const std::string& value, ImplicitArgPolicy arg_policy = ImplicitArgPolicy::Enabled) override
  {
    throw std::runtime_error("STUB: not implemented");
}

  std::shared_ptr<Value>
  no_implicit_value() override
  {
    throw std::runtime_error("STUB: not implemented");
}

  std::string
  get_default_value() const override
  {
    throw std::runtime_error("STUB: not implemented");
}

  std::string
  get_implicit_value() const override
  {
    throw std::runtime_error("STUB: not implemented");
}

  bool
  is_boolean() const override
  {
    throw std::runtime_error("STUB: not implemented");
}

  const T&
  get() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  protected:
  std::shared_ptr<T> m_result{};
  T* m_store{};

  bool m_default = false;
  bool m_implicit = false;

  // NOTE: Only meaningful when m_implicit == true
  ImplicitArgPolicy m_implicit_arg_policy = ImplicitArgPolicy::Enabled;

  std::string m_default_value{};
  std::string m_implicit_value{};
};

template <typename T>
class standard_value : public abstract_value<T>
{
  public:
  using abstract_value<T>::abstract_value;

  CXXOPTS_NODISCARD
  std::shared_ptr<Value>
  clone() const override
  {
    throw std::runtime_error("STUB: not implemented");
}
};

template <>
class standard_value<bool> : public abstract_value<bool>
{
  public:
  standard_value()
  {
    throw std::runtime_error("STUB: not implemented");
}

  explicit standard_value(bool* b)
  : abstract_value(b)
  {
    throw std::runtime_error("STUB: not implemented");
}

  std::shared_ptr<Value>
  clone() const override
  {
    throw std::runtime_error("STUB: not implemented");
}

  private:

  void
  set_default_and_implicit()
  {
    throw std::runtime_error("STUB: not implemented");
}
};

} // namespace values

template <typename T>
std::shared_ptr<Value>
value()
{
    throw std::runtime_error("STUB: not implemented");
}

template <typename T>
std::shared_ptr<Value>
value(T& t)
{
    throw std::runtime_error("STUB: not implemented");
}

class OptionAdder;

CXXOPTS_NODISCARD
inline
const std::string&
first_or_empty(const OptionNames& long_names)
{
    throw std::runtime_error("STUB: not implemented");
}

class OptionDetails
{
  public:
  OptionDetails
  (
    std::string short_,
    OptionNames long_,
    String desc,
    std::shared_ptr<const Value> val
  )
  : m_short(std::move(short_))
  , m_long(std::move(long_))
  , m_desc(std::move(desc))
  , m_value(std::move(val))
  , m_count(0)
  {
    throw std::runtime_error("STUB: not implemented");
}

  OptionDetails(const OptionDetails& rhs)
  : m_desc(rhs.m_desc)
  , m_value(rhs.m_value->clone())
  , m_count(rhs.m_count)
  {
    throw std::runtime_error("STUB: not implemented");
}

  OptionDetails(OptionDetails&& rhs) = default;

  CXXOPTS_NODISCARD
  const String&
  description() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  CXXOPTS_NODISCARD
  const Value&
  value() const {
    throw std::runtime_error("STUB: not implemented");
}

  CXXOPTS_NODISCARD
  std::shared_ptr<Value>
  make_storage() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  CXXOPTS_NODISCARD
  const std::string&
  short_name() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  CXXOPTS_NODISCARD
  const std::string&
  first_long_name() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  CXXOPTS_NODISCARD
  const std::string&
  essential_name() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  CXXOPTS_NODISCARD
  const OptionNames &
  long_names() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  std::size_t
  hash() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  private:
  std::string m_short{};
  OptionNames m_long{};
  String m_desc{};
  std::shared_ptr<const Value> m_value{};
  int m_count;

  std::size_t m_hash{};
};

struct HelpOptionDetails
{
  std::string s;
  OptionNames l;
  String desc;
  bool has_default;
  std::string default_value;
  bool has_implicit;
  std::string implicit_value;
  std::string arg_help;
  bool is_container;
  bool is_boolean;
};

struct HelpGroupDetails
{
  std::string name{};
  std::string description{};
  std::vector<HelpOptionDetails> options{};
};

class OptionValue
{
  public:
  void
  add
  (
    const std::shared_ptr<const OptionDetails>& details,
    const std::string& text
  )
  {
    throw std::runtime_error("STUB: not implemented");
}

  void
  parse
  (
    const std::shared_ptr<const OptionDetails>& details,
    const std::string& text
  )
  {
    throw std::runtime_error("STUB: not implemented");
}

  void
  parse_default(const std::shared_ptr<const OptionDetails>& details)
  {
    throw std::runtime_error("STUB: not implemented");
}

  void
  parse_no_value(const std::shared_ptr<const OptionDetails>& details)
  {
    throw std::runtime_error("STUB: not implemented");
}

#if defined(CXXOPTS_NULL_DEREF_IGNORE)
CXXOPTS_DIAGNOSTIC_PUSH
CXXOPTS_IGNORE_WARNING("-Wnull-dereference")
#endif

  CXXOPTS_NODISCARD
  std::size_t
  count() const noexcept
  {
    abort();
}

#if defined(CXXOPTS_NULL_DEREF_IGNORE)
CXXOPTS_DIAGNOSTIC_POP
#endif

  // TODO: maybe default options should count towards the number of arguments
  CXXOPTS_NODISCARD
  bool
  has_default() const noexcept
  {
    abort();
}

  template <typename T>
  const T&
  as() const
  {
    throw std::runtime_error("STUB: not implemented");
}

#ifdef CXXOPTS_HAS_OPTIONAL
  template <typename T>
  std::optional<T>
  as_optional() const
  {
    throw std::runtime_error("STUB: not implemented");
}
#endif

  private:
  void
  ensure_value(const std::shared_ptr<const OptionDetails>& details)
  {
    throw std::runtime_error("STUB: not implemented");
}


  const OptionNames * m_long_names = nullptr;
  // Holding this pointer is safe, since OptionValue's only exist in key-value pairs,
  // where the key has the string we point to.
  std::shared_ptr<Value> m_value{};
  std::size_t m_count = 0;
  bool m_default = false;
};

class KeyValue
{
  public:
  KeyValue(std::string key_, std::string value_) noexcept
  : m_key(std::move(key_))
  , m_value(std::move(value_))
  {
    abort();
}

  CXXOPTS_NODISCARD
  const std::string&
  key() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  CXXOPTS_NODISCARD
  const std::string&
  value() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  template <typename T>
  T
  as() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  private:
  std::string m_key;
  std::string m_value;
};

using ParsedHashMap = std::unordered_map<std::size_t, OptionValue>;
using NameHashMap = std::unordered_map<std::string, std::size_t>;

class ParseResult
{
  public:
  class Iterator
  {
    public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = KeyValue;
    using difference_type = void;
    using pointer = const KeyValue*;
    using reference = const KeyValue&;

    Iterator() = default;
    Iterator(const Iterator&) = default;

// GCC complains about m_iter not being initialised in the member
// initializer list
CXXOPTS_DIAGNOSTIC_PUSH
CXXOPTS_IGNORE_WARNING("-Weffc++")
    Iterator(const ParseResult *pr, bool end=false)
    : m_pr(pr)
    {
    throw std::runtime_error("STUB: not implemented");
}
CXXOPTS_DIAGNOSTIC_POP

    Iterator& operator++()
    {
    throw std::runtime_error("STUB: not implemented");
}

    Iterator operator++(int)
    {
    throw std::runtime_error("STUB: not implemented");
}

    bool operator==(const Iterator& other) const
    {
    throw std::runtime_error("STUB: not implemented");
}

    bool operator!=(const Iterator& other) const
    {
    throw std::runtime_error("STUB: not implemented");
}

    const KeyValue& operator*()
    {
    throw std::runtime_error("STUB: not implemented");
}

    const KeyValue* operator->()
    {
    throw std::runtime_error("STUB: not implemented");
}

    private:
    const ParseResult* m_pr;
    std::vector<KeyValue>::const_iterator m_iter;
    bool m_sequential = true;
  };

  ParseResult() = default;
  ParseResult(const ParseResult&) = default;

  ParseResult(NameHashMap&& keys, ParsedHashMap&& values, std::vector<KeyValue> sequential,
          std::vector<KeyValue> default_opts, std::vector<std::string>&& unmatched_args)
  : m_keys(std::move(keys))
  , m_values(std::move(values))
  , m_sequential(std::move(sequential))
  , m_defaults(std::move(default_opts))
  , m_unmatched(std::move(unmatched_args))
  {
    throw std::runtime_error("STUB: not implemented");
}

  ParseResult& operator=(ParseResult&&) = default;
  ParseResult& operator=(const ParseResult&) = default;

  Iterator
  begin() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  Iterator
  end() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  std::size_t
  count(const std::string& o) const
  {
    throw std::runtime_error("STUB: not implemented");
}

  bool
  contains(const std::string& o) const
  {
    throw std::runtime_error("STUB: not implemented");
}

  const OptionValue&
  operator[](const std::string& option) const
  {
    throw std::runtime_error("STUB: not implemented");
}

#ifdef CXXOPTS_HAS_OPTIONAL
  template <typename T>
  std::optional<T>
  as_optional(const std::string& option) const
  {
    throw std::runtime_error("STUB: not implemented");
}
#endif

  const std::vector<KeyValue>&
  arguments() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  const std::vector<std::string>&
  unmatched() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  const std::vector<KeyValue>&
  defaults() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  const std::string
  arguments_string() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  private:
  NameHashMap m_keys{};
  ParsedHashMap m_values{};
  std::vector<KeyValue> m_sequential{};
  std::vector<KeyValue> m_defaults{};
  std::vector<std::string> m_unmatched{};
};

struct Option
{
  Option
  (
    std::string opts,
    std::string desc,
    std::shared_ptr<const Value>  value = ::cxxopts::value<bool>(),
    std::string arg_help = ""
  )
  : opts_(std::move(opts))
  , desc_(std::move(desc))
  , value_(std::move(value))
  , arg_help_(std::move(arg_help))
  {
    throw std::runtime_error("STUB: not implemented");
}

  std::string opts_;
  std::string desc_;
  std::shared_ptr<const Value> value_;
  std::string arg_help_;
};

using OptionMap = std::unordered_map<std::string, std::shared_ptr<OptionDetails>>;
using PositionalList = std::vector<std::string>;
using PositionalListIterator = PositionalList::const_iterator;

class OptionParser
{
  public:
  OptionParser(const OptionMap& options, const PositionalList& positional, bool allow_unrecognised)
  : m_options(options)
  , m_positional(positional)
  , m_allow_unrecognised(allow_unrecognised)
  {
    throw std::runtime_error("STUB: not implemented");
}

  ParseResult
  parse(int argc, const char* const* argv);

  bool
  consume_positional(const std::string& a, PositionalListIterator& next);

  void
  checked_parse_arg
  (
    int argc,
    const char* const* argv,
    int& current,
    const std::shared_ptr<OptionDetails>& value,
    const std::string& name
  );

  void
  add_to_option(const std::shared_ptr<OptionDetails>& value, const std::string& arg);

  void
  parse_option
  (
    const std::shared_ptr<OptionDetails>& value,
    const std::string& name,
    const std::string& arg = ""
  );

  void
  parse_default(const std::shared_ptr<OptionDetails>& details);

  void
  parse_no_value(const std::shared_ptr<OptionDetails>& details);

  private:

  void finalise_aliases();

  const OptionMap& m_options;
  const PositionalList& m_positional;

  std::vector<KeyValue> m_sequential{};
  std::vector<KeyValue> m_defaults{};
  bool m_allow_unrecognised;

  ParsedHashMap m_parsed{};
  NameHashMap m_keys{};
};

class Options
{
  public:

  explicit Options(std::string program_name, std::string help_string = "")
  : m_program(std::move(program_name))
  , m_help_string(toLocalString(std::move(help_string)))
  , m_custom_help("[OPTION...]")
  , m_positional_help("positional parameters")
  , m_show_positional(false)
  , m_allow_unrecognised(false)
  , m_width(76)
  , m_tab_expansion(false)
  , m_options(std::make_shared<OptionMap>())
  {
    throw std::runtime_error("STUB: not implemented");
}

  Options&
  positional_help(std::string help_text)
  {
    throw std::runtime_error("STUB: not implemented");
}

  Options&
  custom_help(std::string help_text)
  {
    throw std::runtime_error("STUB: not implemented");
}

  Options&
  show_positional_help()
  {
    throw std::runtime_error("STUB: not implemented");
}

  Options&
  allow_unrecognised_options()
  {
    throw std::runtime_error("STUB: not implemented");
}

  Options&
  set_width(std::size_t width)
  {
    throw std::runtime_error("STUB: not implemented");
}

  Options&
  set_tab_expansion(bool expansion=true)
  {
    throw std::runtime_error("STUB: not implemented");
}

  ParseResult
  parse(int argc, const char* const* argv);

  OptionAdder
  add_options(std::string group = "");

  void
  add_options
  (
    const std::string& group,
    std::initializer_list<Option> options
  );

  void
  add_option
  (
    const std::string& group,
    const Option& option
  );

  void
  add_option
  (
    const std::string& group,
    const std::string& s,
    const OptionNames& l,
    std::string desc,
    const std::shared_ptr<const Value>& value,
    std::string arg_help
  );

  void
  add_option
  (
    const std::string& group,
    const std::string& short_name,
    const std::string& single_long_name,
    std::string desc,
    const std::shared_ptr<const Value>& value,
    std::string arg_help
  )
  {
    throw std::runtime_error("STUB: not implemented");
}

  //parse positional arguments into the given option
  void
  parse_positional(std::string option, PositionalMode mode = PositionalMode::Replace);

  void
  parse_positional(std::vector<std::string> options, PositionalMode mode = PositionalMode::Replace);

  void
  parse_positional(std::initializer_list<std::string> options, PositionalMode mode = PositionalMode::Replace);

  template <typename Iterator>
  void
  parse_positional(Iterator begin, Iterator end, PositionalMode mode = PositionalMode::Replace) {
    throw std::runtime_error("STUB: not implemented");
}

  std::string
  help(const std::vector<std::string>& groups = {}, bool print_usage=true) const;

  std::vector<std::string>
  groups() const;

  const HelpGroupDetails&
  group_help(const std::string& group) const;

  const std::string& program() const
  {
    throw std::runtime_error("STUB: not implemented");
}

  private:

  void
  add_one_option
  (
    const std::string& option,
    const std::shared_ptr<OptionDetails>& details
  );

  String
  help_one_group(const std::string& group) const;

  void
  generate_group_help
  (
    String& result,
    const std::vector<std::string>& groups
  ) const;

  void
  generate_all_groups_help(String& result) const;

  std::string m_program{};
  String m_help_string{};
  std::string m_custom_help{};
  std::string m_positional_help{};
  bool m_show_positional;
  bool m_allow_unrecognised;
  std::size_t m_width;
  bool m_tab_expansion;

  std::shared_ptr<OptionMap> m_options;
  std::vector<std::string> m_positional{};
  std::unordered_set<std::string> m_positional_set{};

  //mapping from groups to help options
  std::vector<std::string> m_group{};
  std::map<std::string, HelpGroupDetails> m_help{};
};

class OptionAdder
{
  public:

  OptionAdder(Options& options, std::string group)
  : m_options(options), m_group(std::move(group))
  {
    throw std::runtime_error("STUB: not implemented");
}

  OptionAdder&
  operator()
  (
    const std::string& opts,
    const std::string& desc,
    const std::shared_ptr<const Value>& value
      = ::cxxopts::value<bool>(),
    std::string arg_help = ""
  );

  private:
  Options& m_options;
  std::string m_group;
};

namespace {
constexpr std::size_t OPTION_LONGEST = 30;
constexpr std::size_t OPTION_DESC_GAP = 2;



String
wrap_text
(
  const String& text,
  std::size_t allowed,
  std::size_t start = 0 // spaces_to_append_at_newline
)
{
    throw std::runtime_error("STUB: not implemented");
}

String
format_option
(
  const HelpOptionDetails& o
)
{
    throw std::runtime_error("STUB: not implemented");
}

String
format_description
(
  const HelpOptionDetails& o,
  std::size_t start,
  std::size_t allowed,
  bool tab_expansion
)
{
    throw std::runtime_error("STUB: not implemented");
}


} // namespace

inline
void
Options::add_options
(
  const std::string &group,
  std::initializer_list<Option> options
)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
OptionAdder
Options::add_options(std::string group)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
OptionAdder&
OptionAdder::operator()
(
  const std::string& opts,
  const std::string& desc,
  const std::shared_ptr<const Value>& value,
  std::string arg_help
)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
OptionParser::parse_default(const std::shared_ptr<OptionDetails>& details)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
OptionParser::parse_no_value(const std::shared_ptr<OptionDetails>& details)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
OptionParser::parse_option
(
  const std::shared_ptr<OptionDetails>& value,
  const std::string& /*name*/,
  const std::string& arg
)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
OptionParser::checked_parse_arg
(
  int argc,
  const char* const* argv,
  int& current,
  const std::shared_ptr<OptionDetails>& value,
  const std::string& name
)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
OptionParser::add_to_option(const std::shared_ptr<OptionDetails>& value, const std::string& arg)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
bool
OptionParser::consume_positional(const std::string& a, PositionalListIterator& next)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
Options::parse_positional(std::string option, PositionalMode mode)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
Options::parse_positional(std::vector<std::string> options, PositionalMode mode)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
Options::parse_positional(std::initializer_list<std::string> options, PositionalMode mode)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
ParseResult
Options::parse(int argc, const char* const* argv)
{
    throw std::runtime_error("STUB: not implemented");
}

inline ParseResult
OptionParser::parse(int argc, const char* const* argv)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
OptionParser::finalise_aliases()
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
Options::add_option
(
  const std::string& group,
  const Option& option
)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
Options::add_option
(
  const std::string& group,
  const std::string& s,
  const OptionNames& l,
  std::string desc,
  const std::shared_ptr<const Value>& value,
  std::string arg_help
)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
Options::add_one_option
(
  const std::string& option,
  const std::shared_ptr<OptionDetails>& details
)
{
    throw std::runtime_error("STUB: not implemented");
}

inline
String
Options::help_one_group(const std::string& g) const
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
Options::generate_group_help
(
  String& result,
  const std::vector<std::string>& print_groups
) const
{
    throw std::runtime_error("STUB: not implemented");
}

inline
void
Options::generate_all_groups_help(String& result) const
{
    throw std::runtime_error("STUB: not implemented");
}

inline
std::string
Options::help(const std::vector<std::string>& help_groups, bool print_usage) const
{
    throw std::runtime_error("STUB: not implemented");
}

inline
std::vector<std::string>
Options::groups() const
{
    throw std::runtime_error("STUB: not implemented");
}

inline
const HelpGroupDetails&
Options::group_help(const std::string& group) const
{
    throw std::runtime_error("STUB: not implemented");
}

} // namespace cxxopts

#endif //CXXOPTS_HPP_INCLUDED
