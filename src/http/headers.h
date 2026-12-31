#ifndef HTTP_HEADERS_H_
#define HTTP_HEADERS_H_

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
  void Add(Field field) { fields_.push_back(std::move(field)); }

  void Add(std::string name, std::string value) {
    fields_.push_back(
        Field{.name = std::move(name), .value = std::move(value)});
  }

  [[nodiscard]] std::size_t Size() const { return fields_.size(); }

  [[nodiscard]] std::vector<std::string> FindAllValues(
      std::string_view name) const {
    std::vector<std::string> values;
    for (const auto& field : fields_) {
      if (IsSameName(name, field.name)) {
        values.push_back(field.value);
      }
    }

    return values;
  }

  [[nodiscard]] const std::vector<Field>& Fields() const noexcept {
    return fields_;
  }

 private:
  [[nodiscard]] static char ToLowerLatin(char letter) {
    if (letter >= 'A' && letter <= 'Z') {
      return static_cast<char>(letter + 'a' - 'A');
    }
    return letter;
  }

  // сделать без std::tolower
  static bool IsSameName(std::string_view name1, std::string_view name2) {
    if (name1.size() != name2.size()) {
      return false;
    }

    for (std::size_t i = 0; i < name1.size(); i++) {
      if (ToLowerLatin(name1[i]) != ToLowerLatin(name2[i])) {
        return false;
      }
    }

    return true;
  }

  std::vector<Field> fields_;
};

}  // namespace http

#endif