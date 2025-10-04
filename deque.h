#include <algorithm>
#include <cstring>
#include <iostream>
#include <type_traits>
#include <utility>

template<typename T>
class Deque {
public:
  template <bool is_const>
  class iterator_t;
  using iterator = iterator_t<false>;
  using const_iterator = iterator_t<true>;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

private:
  static const size_t inner_sz_ = 16;
  T** outer_array_;
  size_t outer_size_;
  size_t left_bound_; // where push_back is expected to put a new element
  size_t right_bound_; // where push_front is expected to put a new element
  size_t left_outer_bound_; // index of subarray where left_bound_ is located
  size_t right_outer_bound_; // index of subarray where right_bound_ is located
  size_t size_;

  static void swap_deque(Deque& first, Deque& second) noexcept {
    std::swap(first.outer_size_, second.outer_size_);
    std::swap(first.left_bound_, second.left_bound_);
    std::swap(first.right_bound_, second.right_bound_);
    std::swap(first.left_outer_bound_, second.left_outer_bound_);
    std::swap(first.right_outer_bound_, second.right_outer_bound_);
    std::swap(first.outer_array_, second.outer_array_);
    std::swap(first.size_, second.size_);
  }

  void allocate_inner_arrays() {
    size_t last_allocated_array = 0;
    try {
      for (; last_allocated_array < outer_size_; ++last_allocated_array) {
        outer_array_[last_allocated_array] = reinterpret_cast<T*>(new char[inner_sz_ * sizeof(T)]);
      }
    } catch(...) {
      for (size_t i = 0; i < last_allocated_array; ++i) {
        delete[] reinterpret_cast<char*>(outer_array_[i]);
      }
      throw;
    }
  }

  void reallocate_outer_array() {
    size_t old_size = right_outer_bound_ - left_outer_bound_ + 1;
    T** new_array = new T*[old_size * 3];
    for (size_t i = 0; i < old_size; ++i) {
      new_array[i] = reinterpret_cast<T*>(new char[inner_sz_ * sizeof(T)]);
    }
    for (size_t i = old_size; i < old_size * 2; ++i) {
      new_array[i] = outer_array_[left_outer_bound_ + i - old_size];
    }
    for (size_t i = old_size * 2; i < old_size * 3; ++i) {
      new_array[i] = reinterpret_cast<T*>(new char[inner_sz_ * sizeof(T)]);
    }
    delete[] outer_array_;
    outer_array_ = new_array;
    outer_size_ = old_size * 3;
    left_outer_bound_ = old_size;
    right_outer_bound_ = old_size * 2 - 1;
  }

  void clear_placed_elements_until(size_t index) {
    for (size_t i = 0; i < index; ++i) {
      (*this)[i].~T();
    }
    for (size_t i = 0; i < outer_size_; ++i) {
      delete[] reinterpret_cast<char*>(outer_array_[i]);
    }
    delete[] outer_array_;
  }

public:
  Deque() : outer_array_(new T*[2]) {
    outer_size_ = 2;
    allocate_inner_arrays();
    right_bound_ = 0;
    left_bound_ = inner_sz_ - 1;
    right_outer_bound_ = 1;
    left_outer_bound_ = 0;
    size_ = 0;
  }

  explicit Deque(int size) {
    size_t last_placed_element_index = 0;
    try {
      outer_size_ = std::max(static_cast<int>(size / inner_sz_ + (size % inner_sz_ == 0) + 1), 2);
      outer_array_ = new T*[outer_size_];
      allocate_inner_arrays();
      right_bound_ = (size - (outer_size_ - 2) * inner_sz_) / 2;
      left_bound_ = inner_sz_ - 1 - (size - (outer_size_ - 2) * inner_sz_) + right_bound_;
      right_outer_bound_ = outer_size_ - 1;
      left_outer_bound_ = 0;
      size_ = size;
      for (int i = 0; i < size; ++i) {
        new (&(*this)[i]) T();
        ++last_placed_element_index;
      }
    } catch(...) {
      clear_placed_elements_until(last_placed_element_index);
      throw;
    }
  }

  Deque(int size, const T& exemplar) {
    size_t last_placed_element_index = 0;
    try {
      outer_size_ = std::max(static_cast<int>(size / inner_sz_ + (size % inner_sz_ == 0) + 1), 2);
      outer_array_ = new T*[outer_size_];
      allocate_inner_arrays();
      right_bound_ = (size - (outer_size_ - 2) * inner_sz_) / 2;
      left_bound_ = inner_sz_ - 1 - (size - (outer_size_ - 2) * inner_sz_) + right_bound_;
      right_outer_bound_ = outer_size_ - 1;
      left_outer_bound_ = 0;
      size_ = size;
      for (int i = 0; i < size; ++i) {
        new (&(*this)[i]) T(exemplar);
        ++last_placed_element_index;
      }
    } catch(...) {
      clear_placed_elements_until(last_placed_element_index);
      throw;
    }
  }

  Deque (const Deque& other_deque_) {
    size_t last_copied_element_index = 0;
    try {
      outer_size_ = other_deque_.outer_size_;
      outer_array_ = new T*[outer_size_];
      allocate_inner_arrays();
      right_bound_ = other_deque_.right_bound_;
      left_bound_ = other_deque_.left_bound_;
      right_outer_bound_ = other_deque_.right_outer_bound_;
      left_outer_bound_ = other_deque_.left_outer_bound_;
      size_ = other_deque_.size_;
      for (size_t i = 0; i < other_deque_.size(); ++i) {
        new (&(*this)[i]) T(other_deque_[i]);
        ++last_copied_element_index;
      }
    } catch(...) {
      clear_placed_elements_until(last_copied_element_index);
      throw;
    }
  }

  ~Deque() {
    clear_placed_elements_until(size());
  }

  T& operator[](size_t ind) noexcept {
    iterator destination = begin() + ind;
    return *destination;
  }

  const T& operator[](size_t ind) const noexcept {
    const_iterator destination = begin() + ind;
    return *destination;
  }

  T& at(size_t ind) {
    if (ind >= size()) {
      throw std::out_of_range("An exception: there is no element with this index\n");
    }
    return (*this)[ind];
  }

  const T& at(size_t ind) const {
    if (ind >= size()) {
      throw std::out_of_range("An exception: there is no element with this index\n");
    }
    return (*this)[ind];
  }

  size_t size() const {
    return size_;
  }

  Deque& operator=(const Deque& other_deque_) {
    if (outer_array_ == other_deque_.outer_array_) {
      return *this;
    }
    Deque<T> new_deque_(other_deque_);
    swap_deque(new_deque_, *this);
    return *this;
  }

  void push_back(const T& new_element) {
    new (outer_array_[right_outer_bound_] + right_bound_)  T(new_element);
    if (right_bound_ < (inner_sz_ - 1)) {
      ++right_bound_;
    } else {
      if (right_outer_bound_ >= (outer_size_ - 1)) {
        reallocate_outer_array();
      }
      ++right_outer_bound_;
      right_bound_ = 0;
    }
    ++size_;
  }

  void push_front(const T& new_element) {
    new (outer_array_[left_outer_bound_] + left_bound_)  T(new_element);
    if (left_bound_ > 0) {
      --left_bound_;
    } else {
      if (left_outer_bound_ <= 0) {
        reallocate_outer_array();
      }
      --left_outer_bound_;
      left_bound_ = (inner_sz_ - 1);
    }
    ++size_;
  }

  void pop_back() noexcept {
    if (right_bound_ == 0) {
      --right_outer_bound_;
      right_bound_ = inner_sz_ - 1;
    } else {
      --right_bound_;
    }
    outer_array_[right_outer_bound_][right_bound_].~T();
    --size_;
  }

  void pop_front() noexcept {
    if (left_bound_ == inner_sz_ - 1) {
      ++left_outer_bound_;
      left_bound_ = 0;
    } else {
      ++left_bound_;
    }
    outer_array_[left_outer_bound_][left_bound_].~T();
    --size_;
  }

  void insert(iterator position, const T& new_element) {
    iterator on_element = end();
    push_back(new_element);
    while (on_element > position) {
      std::swap(*on_element, *(on_element - 1));
      --on_element;
    }
  }

  void erase(iterator position) {
    while (position < (end() - 1)) {
      std::swap(*position, *(position + 1));
      ++position;
    }
    pop_back();
  }

  template <bool is_const>
  class iterator_t {
  private:
    T** pointer_to_array_;
    T* array_;
    size_t inner_index_;

  public:
    using iterator_category = std::random_access_iterator_tag;
    using difference_type = int;
    using value_type = std::conditional_t<is_const, const T, T>;
    using pointer = std::conditional_t<is_const, const T*, T*>;
    using reference = std::conditional_t<is_const, const T&, T&>;

    iterator_t(const iterator_t& other) = default;
    iterator_t(T** pointer, size_t index) : pointer_to_array_(pointer), inner_index_(index) {
      array_ = pointer_to_array_[inner_index_ / inner_sz_];
    }
    ~iterator_t() = default;

    operator iterator_t<true>() const noexcept {
      return iterator_t<true>(pointer_to_array_, array_, inner_index_);
    }

    iterator_t& operator++() noexcept {
      *this += 1;
      return *this;
    }

    iterator_t operator++(int) noexcept {
      iterator_t new_it(*this);
      ++(*this);
      return new_it;
    }

    iterator_t& operator--() noexcept {
      *this -= 1;
      return *this;
    }

    iterator_t operator--(int) noexcept {
      iterator_t new_it(*this);
      --(*this);
      return new_it;
    }

    iterator_t& operator+=(int n) noexcept {
      if (n < 0) {
        *this -= -n;
        return *this;
      }
      inner_index_ += n;
      pointer_to_array_ += inner_index_ / inner_sz_;
      array_ = *pointer_to_array_;
      inner_index_ %= inner_sz_;
      return *this;
    }

    iterator_t operator+(int n) const noexcept {
      iterator_t new_it(*this);
      new_it += n;
      return new_it;
    }

    iterator_t& operator-=(int n) noexcept {
      if (n < 0) {
        *this += -n;
        return *this;
      }
      if (inner_index_ >= (n % inner_sz_)) {
        inner_index_ -= (n % inner_sz_);
        pointer_to_array_ -= (n / inner_sz_);
        array_ = *pointer_to_array_;
      } else {
        inner_index_ -= ((n % inner_sz_) - inner_sz_);
        pointer_to_array_ -= ((n / inner_sz_) + 1);
        array_ = *pointer_to_array_;
      }
      return *this;
    }

    iterator_t operator-(int n) const noexcept {
      iterator_t new_it(*this);
      new_it -= n;
      return new_it;
    }

    std::strong_ordering operator<=>(iterator_t other) const noexcept {
      if (pointer_to_array_ == other.pointer_to_array_) {
        if (inner_index_ < other.inner_index_) {
          return std::strong_ordering::less;
        }
        if (inner_index_ == other.inner_index_) {
          return std::strong_ordering::equal;
        }
        if (inner_index_ > other.inner_index_) {
          return std::strong_ordering::greater;
        }
      }
      if (pointer_to_array_ < other.pointer_to_array_) {
        return std::strong_ordering::less;
      }
      if (pointer_to_array_ == other.pointer_to_array_) {
        return std::strong_ordering::equal;
      }
      if (pointer_to_array_ > other.pointer_to_array_) {
        return std::strong_ordering::greater;
      }
      return std::strong_ordering::equal;
    }

    bool operator==(iterator_t other) const noexcept {
      return pointer_to_array_ == other.pointer_to_array_ &&
             inner_index_ == other.inner_index_;
    }

    int operator-(iterator_t other) const noexcept {
      int diff = (pointer_to_array_ - other.pointer_to_array_) * inner_sz_ + inner_index_ -
                 other.inner_index_;
      return diff;
    }

    reference operator*() const noexcept {
      return array_[inner_index_ % inner_sz_];
    }

    pointer operator->() const noexcept {
      return ((*pointer_to_array_) + inner_index_);
    }
  };

  iterator begin() noexcept {
    if (left_bound_ == (inner_sz_ - 1)) {
      return iterator(outer_array_ + (left_outer_bound_ + 1), 0);
    }
    return iterator(outer_array_ + left_outer_bound_, left_bound_ + 1);
  }

  iterator end() noexcept {
    return iterator(outer_array_ + right_outer_bound_, right_bound_);
  }

  const_iterator begin() const noexcept {
    return cbegin();
  }

  const_iterator end() const noexcept {
    return const_iterator(outer_array_ + right_outer_bound_, right_bound_);
  }

  const_iterator cbegin() const noexcept {
    if (left_bound_ == (inner_sz_ - 1)) {
      return const_iterator(outer_array_ + (left_outer_bound_ + 1), 0);
    }
    return const_iterator(outer_array_ + left_outer_bound_, left_bound_ + 1);
  }

  const_iterator cend() const noexcept {
    return const_iterator(outer_array_ + right_outer_bound_, right_bound_);
  }

  reverse_iterator rbegin() noexcept {
    return std::reverse_iterator(end());
  }

  reverse_iterator rend() noexcept {
    return std::reverse_iterator(begin());
  }

  const_reverse_iterator rbegin() const noexcept {
    return std::reverse_iterator(end());
  }

  const_reverse_iterator rend() const noexcept {
    return std::reverse_iterator(begin());
  }

  const_reverse_iterator crbegin() const noexcept {
    return std::reverse_iterator(cend());
  }

  const_reverse_iterator crend() const noexcept {
    return std::reverse_iterator(cbegin());
  }
};