#ifndef HTTP_HEADERS_H_
#define HTTP_HEADERS_H_

#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace http {

struct Field {
  std::string name;
  std::string value;
};

class Headers {
 public:
  void Add(Field&& field) { headers_.push_back(std::move(field)); }

  void Add(const Field& field) { headers_.push_back(field); }

  [[nodiscard]] size_t Size() const { return headers_.size(); }

  [[nodiscard]] std::vector<std::string> FindAll(std::string_view name) const {
    std::vector<std::string> values;
    for (const auto& field : headers_) {
      if (NameEquals(name, field.name)) {
        values.push_back(field.value);
      }
    }

    return values;
  }

  [[nodiscard]] const std::vector<Field>& All() const noexcept {
    return headers_;
  }

 private:
  static bool NameEquals(std::string_view name1, std::string_view name2) {
    if (name1.size() != name2.size()) {
      return false;
    }

    for (size_t i = 0; i < name1.size(); i++) {
      if (std::tolower(name1[i]) != std::tolower(name2[i])) {
        return false;
      }
    }

    return true;
  }

  std::vector<Field> headers_;
};

}  // namespace http

#endif