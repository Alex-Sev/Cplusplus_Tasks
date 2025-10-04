#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

class BigInteger;

bool operator!=(const BigInteger& big_int_1, const BigInteger& big_int_2);
bool operator==(const BigInteger& big_int_1, const BigInteger& big_int_2);
bool operator<(const BigInteger& big_int_1, const BigInteger& big_int_2);
bool operator>(const BigInteger& big_int_1, const BigInteger& big_int_2);
bool operator>=(const BigInteger& big_int_1, const BigInteger& big_int_2);
BigInteger operator+(const BigInteger& big_int_1, const BigInteger& big_int_2);
BigInteger operator-(const BigInteger& big_int_1, const BigInteger& big_int_2);
BigInteger operator*(const BigInteger& big_int_1, const BigInteger& big_int_2);
BigInteger operator/(const BigInteger& big_int_1, const BigInteger& big_int_2);
std::ostream& operator<<(std::ostream& out, const BigInteger& a_big_int);
BigInteger operator""_bi(const char* input);
BigInteger absVal(BigInteger a_big_int);

class BigInteger {
 private:
  static const int kRadSize = 1000000000;
  std::vector<u_int64_t> radices_;
  u_int64_t max_radix_;
  bool is_negative_;
  void EraseLeadingZeros() {
    while ((radices_[max_radix_ - 1] == 0) && (max_radix_ > 1)) {
      radices_.pop_back();
      --max_radix_;
    }
  }
  BigInteger(u_int64_t left, u_int64_t right, const std::vector<u_int64_t>& radices) {
    max_radix_ = right - left;
    radices_ = std::vector<u_int64_t>(radices.begin() + left, radices.begin() + right);
    is_negative_ = false;
    EraseLeadingZeros();
  }
  void toNextRadix(u_int64_t radix) {
    while(radices_[radix] > kRadSize) {
      if(radix == max_radix_) {
        radices_.push_back(radices_[radix] / kRadSize);
        ++max_radix_;
        return;
      } else {
        radices_[radix + 1] += radices_[radix] / kRadSize;
      }
      radices_[radix] %= kRadSize;
      ++radix;
    }
  }
 public:
  std::vector<u_int64_t> Radices() const {
    return radices_;
  }
  u_int64_t MaxRadix() const {
    return max_radix_;
  }
  bool IsNegative() const {
    return is_negative_;
  }
  BigInteger() {
    radices_ = std::vector<u_int64_t>(0);
    max_radix_ = 0;
    is_negative_ = false;
  }
  BigInteger(int an_integer) {
    is_negative_ = (an_integer < 0);
    radices_.push_back(abs(an_integer) % kRadSize);
    max_radix_ = 1;
    if (an_integer / kRadSize > 0) {
      radices_.push_back(abs(an_integer) / kRadSize);
      ++max_radix_;
    }
  }
  explicit BigInteger(u_int64_t a_radix) {
    is_negative_ = (a_radix < 0);
    radices_.push_back(a_radix % kRadSize);
    max_radix_ = 1;
    if (a_radix / kRadSize > 0) {
      radices_.push_back(a_radix / kRadSize);
      ++max_radix_;
    }
  }
  BigInteger(const std::string& a_string) {
    is_negative_ = false;
    int minus_index = 0;
    while (a_string[minus_index] == '-') {
      is_negative_ = !is_negative_;
      ++minus_index;
    }
    int first_element = minus_index;
    int index = a_string.length() - 9;
    size_t curr_radix = 0;
    max_radix_ = 0;
    while (curr_radix * 9 < a_string.length() - first_element) {
      radices_.push_back(stoll(a_string.substr(
        std::max(index, first_element),index + 9 - std::max(index, first_element))));
      ++max_radix_;
      ++curr_radix;
      index -= 9;
    }
  }
  explicit operator bool() const {
    return !(*this == 0_bi);
  }
  std::string toString() const {
    std::string converted = is_negative_ ? "-" : "";
    converted += std::to_string(radices_[max_radix_ - 1]);
    for (u_int64_t i = max_radix_ - 1; i > 0; --i) {
      converted += std::to_string(kRadSize + radices_[i - 1]).substr(1,9);
    }
    return converted;
  }
  BigInteger operator-() const {
    BigInteger temp = *this;
    if (temp != 0_bi) {
      temp.is_negative_ = !temp.is_negative_;
    }
    return temp;
  }
  BigInteger& operator+=(const BigInteger& a_big_int) {
    if (a_big_int == 0_bi) {
      return *this;
    }
    if (is_negative_ == a_big_int.is_negative_) {
      u_int64_t to_next_radix = 0;
      for (u_int64_t i = 0; i < std::min(max_radix_, a_big_int.max_radix_); ++i) {
        u_int64_t prev_rad = radices_[i];
        radices_[i] = (radices_[i] + a_big_int.radices_[i] + to_next_radix) % kRadSize;
        to_next_radix = (prev_rad + a_big_int.radices_[i] + to_next_radix) / kRadSize;
      }
      if (max_radix_ > a_big_int.max_radix_) {
        for (u_int64_t i = a_big_int.max_radix_; i < max_radix_; ++i) {
          u_int64_t prev_rad = radices_[i];
          radices_[i] = (radices_[i] + to_next_radix) % kRadSize;
          to_next_radix = (prev_rad + to_next_radix) / kRadSize;
        }
      }
      if (max_radix_ < a_big_int.max_radix_) {
        for (u_int64_t i = max_radix_; i < a_big_int.max_radix_; ++i) {
          radices_.push_back((a_big_int.radices_[i] + to_next_radix) % kRadSize);
          ++max_radix_;
          to_next_radix = (a_big_int.radices_[i] + to_next_radix) / kRadSize;
        }
      }
      if (to_next_radix > 0) {
        radices_.push_back(1);
        ++max_radix_;
      }
      return *this;
    }
    return *this -= (-a_big_int);
  }
  BigInteger& operator-=(const BigInteger& a_big_int) {
    if (is_negative_ == a_big_int.is_negative_) {
      if (a_big_int == *this) {
        *this = 0;
        return *this;
      }
      if (a_big_int > *this) {
        BigInteger temp = a_big_int;
        int to_next_radix = 0;
        u_int64_t prev_rad;
        for (u_int64_t i = 0; i < max_radix_; ++i) {
          prev_rad = temp.radices_[i];
          temp.radices_[i] = (temp.radices_[i] + kRadSize - radices_[i] + to_next_radix) % kRadSize;
          to_next_radix = (prev_rad + 1 + to_next_radix >= radices_[i] + 1) - 1;
        }
        for (u_int64_t i = max_radix_; i < temp.max_radix_; ++i) {
          prev_rad = temp.radices_[i];
          temp.radices_[i] = (temp.radices_[i] + kRadSize + to_next_radix) % kRadSize;
          to_next_radix = std::max(to_next_radix, (prev_rad != 0) - 1);
        }
        temp.EraseLeadingZeros();
        *this = -temp;
        return *this;
      }
      if (a_big_int < *this) {
        int to_next_radix = 0;
        u_int64_t prev_rad;
        for (u_int64_t i = 0; i < a_big_int.max_radix_; ++i) {
          prev_rad = radices_[i];
          radices_[i] = (radices_[i] + kRadSize - a_big_int.radices_[i] + to_next_radix) % kRadSize;
          to_next_radix = (prev_rad + 1 + to_next_radix >= a_big_int.radices_[i] + 1) - 1;
        }
        for (u_int64_t i = a_big_int.max_radix_; i < max_radix_; ++i) {
          prev_rad = radices_[i];
          radices_[i] = (radices_[i] + kRadSize + to_next_radix) % kRadSize;
          to_next_radix = std::max(to_next_radix, (prev_rad != 0) - 1);
        }
        EraseLeadingZeros();
        return *this;
      }
      return *this;
    }
    return *this += (-a_big_int);
  }
  BigInteger& operator*=(const BigInteger& a_big_int) {
    if ((!*this) || (!a_big_int)) {
      *this = 0;
      return *this;
    }
    bool final_neg = (is_negative_ + a_big_int.is_negative_) % 2;
    BigInteger multiple;
    multiple.radices_ = std::vector<u_int64_t>(max_radix_ + a_big_int.max_radix_ + 1, 0);
    multiple.max_radix_ = multiple.radices_.size();
    for (u_int64_t i = 0; i < max_radix_; ++i) {
      for (u_int64_t j = 0; j < a_big_int.max_radix_; ++j) {
        multiple.radices_[i + j] += radices_[i] * a_big_int.radices_[j];
        multiple.toNextRadix(i + j);
      }
    }
    *this = multiple;
    EraseLeadingZeros();
    is_negative_ = final_neg;
    return *this;
  }
  BigInteger& operator++() {
    *this += 1_bi;
    return *this;
  }
  BigInteger& operator--() {
    *this -= 1_bi;
    return *this;
  }
  BigInteger operator++(int) {
    BigInteger temp = *this;
    *this += 1_bi;
    return temp;
  }
  BigInteger operator--(int) {
    BigInteger temp = *this;
    *this -= 1_bi;
    return temp;
  }
  BigInteger& operator/=(const BigInteger& a_big_int) {
    bool final_is_neg = (is_negative_ + a_big_int.is_negative_) % 2;
    is_negative_ = false;
    if (*this < absVal(a_big_int)) {
      *this = 0;
      return *this;
    }
    int64_t left = max_radix_ - a_big_int.max_radix_;
    std::vector<u_int64_t> answers;
    BigInteger temp(left, max_radix_, radices_);
    while (left >= 0) {
      u_int64_t low_factor = 0;
      u_int64_t high_factor = kRadSize;
      while (low_factor < high_factor - 1) {
        u_int64_t mid_factor = (low_factor + high_factor) / 2;
        if (temp < absVal(a_big_int) * BigInteger(mid_factor)) {
          high_factor = mid_factor;
          continue;
        }
        if (temp >= absVal(a_big_int) * BigInteger(mid_factor)) {
          low_factor = mid_factor;
          continue;
        }
      }
      answers.push_back(low_factor);
      temp -= (absVal(a_big_int) * BigInteger(low_factor));
      if (left != 0) {
        temp *= kRadSize;
        temp += radices_[--left];
      } else {
        break;
      }
    }
    std::reverse(answers.begin(), answers.end());
    radices_ = answers;
    max_radix_ = answers.size();
    is_negative_ = final_is_neg;
    EraseLeadingZeros();
    return *this;
  }
  BigInteger& operator%=(const BigInteger& a_big_int) {
    *this = *this - (*this / a_big_int) * a_big_int;
    return *this;
  }
};

std::ostream& operator<<(std::ostream& out, const BigInteger& a_big_int) {
  out << a_big_int.toString();
  return out;
}
std::istream& operator>>(std::istream& in, BigInteger& a_big_int) {
  std::string temp;
  in >> temp;
  a_big_int = temp;
  return in;
}
bool operator==(const BigInteger& big_int_1, const BigInteger& big_int_2) {
  if ((big_int_1.MaxRadix() != big_int_2.MaxRadix()) ||
      (big_int_1.IsNegative() != big_int_2.IsNegative())) {
    return false;
  }
  for (u_int64_t i = 0; i < big_int_1.MaxRadix(); ++i) {
    if (big_int_1.Radices()[i] != big_int_2.Radices()[i]) {
      return false;
    }
  }
  return true;
}
bool operator!=(const BigInteger& big_int_1, const BigInteger& big_int_2) {
  return !(big_int_1 == big_int_2);
}
bool operator<(const BigInteger& big_int_1, const BigInteger& big_int_2) {
  if (big_int_1.IsNegative() != big_int_2.IsNegative()) {
    return big_int_1.IsNegative();
  }
  if ((big_int_1.MaxRadix() != big_int_2.MaxRadix())) {
    return big_int_1.MaxRadix() < big_int_2.MaxRadix();
  }
  for (u_int64_t i = big_int_1.MaxRadix(); i > 0; --i) {
    if (big_int_1.Radices()[i - 1] != big_int_2.Radices()[i - 1]) {
      return big_int_1.Radices()[i - 1] < big_int_2.Radices()[i - 1];
    }
  }
  return false;
}
bool operator>(const BigInteger& big_int_1, const BigInteger& big_int_2) {
  return big_int_2 < big_int_1;
}
bool operator<=(const BigInteger& big_int_1, const BigInteger& big_int_2) {
  return !(big_int_1 > big_int_2);
}
bool operator>=(const BigInteger& big_int_1, const BigInteger& big_int_2) {
  return !(big_int_1 < big_int_2);
}
BigInteger operator+(const BigInteger& big_int_1, const BigInteger& big_int_2) {
  BigInteger temp = big_int_1;
  temp += big_int_2;
  return temp;
}
BigInteger operator-(const BigInteger& big_int_1, const BigInteger& big_int_2) {
  BigInteger temp = big_int_1;
  temp -= big_int_2;
  return temp;
}
BigInteger operator*(const BigInteger& big_int_1, const BigInteger& big_int_2) {
  BigInteger temp = big_int_1;
  temp *= big_int_2;
  return temp;
}
BigInteger operator/(const BigInteger& big_int_1, const BigInteger& big_int_2) {
  BigInteger temp1 = big_int_1;
  temp1 /= big_int_2;
  return temp1;
}
BigInteger operator%(const BigInteger& big_int_1, const BigInteger& big_int_2) {
  BigInteger temp = big_int_1;
  temp %= big_int_2;
  return temp;
}
BigInteger operator""_bi(const char* input) {
  std::string temp = input;
  BigInteger result = temp;
  return result;
}
BigInteger absVal(BigInteger a_big_int) {
  return a_big_int < 0 ? -a_big_int : a_big_int;
}
BigInteger& minimAbs(BigInteger& big_int_1, BigInteger& big_int_2) {
  if (absVal(big_int_1) <= absVal(big_int_2)) {
    return big_int_1;
  }
  return big_int_2;
}
BigInteger& maximAbs(BigInteger& big_int_1, BigInteger& big_int_2) {
  if (absVal(big_int_1) > absVal(big_int_2)) {
    return big_int_1;
  }
  return big_int_2;
}
BigInteger gcd(BigInteger big_int_1, BigInteger big_int_2) {
  while(big_int_1 != 0_bi && big_int_2 != 0_bi) {
    maximAbs(big_int_1, big_int_2) %= minimAbs(big_int_1, big_int_2);
  }
  return maximAbs(big_int_1, big_int_2);
}

class Rational{
 private:
  BigInteger numerator_;
  BigInteger denominator_;
  bool is_negative_;
  void reduce() {
    BigInteger gcdiv = gcd(numerator_, denominator_);
    numerator_ /= gcdiv;
    denominator_ /= gcdiv;
    if (numerator_ == 0_bi) {
      is_negative_ = false;
    }
  };
 public:
  BigInteger Numerator() const {
    return numerator_;
  }
  BigInteger Denominator() const {
    return denominator_;
  }
  bool IsNegative() const {
    return is_negative_;
  }
  Rational () {
    numerator_ = 0;
    denominator_ = 1;
    is_negative_ = false;
  }
  Rational (const BigInteger& a_big_int) {
    numerator_ = absVal(a_big_int);
    denominator_ = 1;
    is_negative_ = a_big_int.IsNegative();
  }
  Rational (int an_integer) {
    numerator_ = absVal(BigInteger(an_integer));
    denominator_ = 1;
    is_negative_ = (an_integer < 0);
  }
  std::string toString() const {
    std::string converted = is_negative_ ? "-" : "";
    converted += numerator_.toString();
    if (denominator_ != 1_bi) {
      converted += "/";
      converted += denominator_.toString();
    }
    return converted;
  }
  std::string asDecimal(u_int64_t precision = 0) const {
    std::string converted = is_negative_ ? "-" : "";
    BigInteger int_part = numerator_ / denominator_;
    converted += int_part.toString();
    if ((numerator_ % denominator_) == 0_bi || precision == 0) {
      return converted;
    }
    converted += ".";
    BigInteger power_of_10 = 1;
    for (u_int64_t i = 0; i < precision; ++i) {
      power_of_10 *= 10;
    }
    BigInteger fractional_part = ((numerator_ * power_of_10) / denominator_) % power_of_10;
    fractional_part = absVal(fractional_part);
    BigInteger buffer_size = precision - fractional_part.toString().size();
    while (buffer_size > 0_bi){
      converted += "0";
      --buffer_size;
    }
    converted += fractional_part.toString();
    return converted;
  }
  explicit operator double() const {
    double result = std::stod(asDecimal(310));
    return result;
  }
  Rational operator-() const {
    Rational temp = *this;
    temp.is_negative_ = !temp.is_negative_;
    return temp;
  }
  Rational& operator+=(const Rational& a_rational) {
    if (is_negative_ == a_rational.is_negative_) {
      numerator_ *= a_rational.denominator_;
      numerator_ += (a_rational.numerator_ * denominator_);
      denominator_ *= a_rational.denominator_;
      reduce();
      return *this;
    }
    return *this -= (-a_rational);
  }
  Rational& operator-=(const Rational& a_rational) {
    if (is_negative_ == a_rational.is_negative_) {
      numerator_ *= a_rational.denominator_;
      numerator_ -= (a_rational.numerator_ * denominator_);
      is_negative_ = (is_negative_ + numerator_.IsNegative()) % 2;
      numerator_ = absVal(numerator_);
      denominator_ *= a_rational.denominator_;
      reduce();
      return *this;
    }
    return *this += (-a_rational);
  }
  Rational& operator*=(const Rational& a_rational) {
    is_negative_ = (is_negative_ + a_rational.is_negative_) % 2;
    numerator_ *= a_rational.numerator_;
    denominator_ *= a_rational.denominator_;
    reduce();
    return *this;
  }
  Rational& operator/=(const Rational& a_rational) {
    is_negative_ = (is_negative_ + a_rational.is_negative_) % 2;
    numerator_ *= a_rational.denominator_;
    denominator_ *= a_rational.numerator_;
    reduce();
    return *this;
  }
};
Rational operator+(const Rational& big_int_1, const Rational& big_int_2) {
  Rational temp = big_int_1;
  temp += big_int_2;
  return temp;
}
Rational operator-(const Rational& big_int_1, const Rational& big_int_2) {
  Rational temp = big_int_1;
  temp -= big_int_2;
  return temp;
}
Rational operator*(const Rational& big_int_1, const Rational& big_int_2) {
  Rational temp = big_int_1;
  temp *= big_int_2;
  return temp;
}
Rational operator/(const Rational& big_int_1, const Rational& big_int_2) {
  Rational temp = big_int_1;
  temp /= big_int_2;
  return temp;
}
bool operator!=(const Rational& rational_1, const Rational& rational_2) {
  if (rational_1.IsNegative() != rational_2.IsNegative() ||
      rational_1.Numerator() != rational_2.Numerator() ||
      rational_1.Denominator() != rational_2.Denominator()) {
    return true;
  } else {
    return false;
  }
}
bool operator==(const Rational& rational_1, const Rational& rational_2) {
  return !(rational_1 != rational_2);
}
bool operator<(const Rational& rational_1, const Rational& rational_2) {
  Rational difference = rational_1 - rational_2;
  return difference.IsNegative();
}
bool operator>(const Rational& rational_1, const Rational& rational_2) {
  return rational_2 < rational_1;
}
bool operator>=(const Rational& rational_1, const Rational& rational_2) {
  return !(rational_1 < rational_2);
}
bool operator<=(const Rational& rational_1, const Rational& rational_2) {
  return !(rational_1 > rational_2);
}
