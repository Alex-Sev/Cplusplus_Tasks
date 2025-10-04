#include <memory>
#include <type_traits>

template<std::size_t N>
struct StackStorage {
  char storage_[N];
  char* top_;
  int available_space_;
  StackStorage() noexcept : top_(storage_), available_space_(N) {}
};

template<typename T, std::size_t N>
class StackAllocator {
 private:
  StackStorage<N>* memory_;

  static T* align_forward(T* pointer, size_t alignment) noexcept {
    if (alignment == 1) {
      return pointer;
    }
    auto temp = reinterpret_cast<uintptr_t>(pointer);
    temp += (alignment - ((temp - 1) % alignment + 1));
    auto aligned = reinterpret_cast<T*>(temp);
    return aligned;
  }

 public:
  using value_type = T;

  StackStorage<N>* get_memory() const { return memory_;}
  char* get_top() const noexcept { return memory_->top_; }

  explicit StackAllocator(StackStorage<N>& memory) noexcept : memory_(&memory) {}
  template<typename U>
  StackAllocator(const StackAllocator<U, N>& other) noexcept : memory_(other.get_memory()) {}
  ~StackAllocator() = default;
  template<typename U>

  StackAllocator& operator=(const StackAllocator<U, N>& other) noexcept {
    memory_ = other.memory_;
  }
  bool operator==(const StackAllocator<T, N>& other) noexcept {
    return (memory_ == other.memory_);
  }

  T* allocate(std::size_t size) {
    T* aligned_old_top = align_forward( reinterpret_cast<T*>(memory_->top_), alignof(T));
    memory_->available_space_ -= (reinterpret_cast<char*>(aligned_old_top) - memory_->top_ + (size * sizeof(T)));
    if (memory_->available_space_ < 0) {
      throw std::bad_alloc();
    }
    memory_->top_ = reinterpret_cast<char*>(aligned_old_top) + (size * sizeof(T));
    return aligned_old_top;
  }
  template<typename U>
  void deallocate(U*, std::size_t) noexcept {};
  template<typename U>
  struct rebind {
    using other = StackAllocator<U, N>;
  };
};

template<typename T, typename Alloc = std::allocator<T>>
class List {

  struct Node;

  struct BaseNode {
    Node* prev_;
    Node* next_;
    BaseNode(Node* prev, Node* next) noexcept : prev_(prev), next_(next) {}
    BaseNode() noexcept : prev_(nullptr), next_(nullptr) {}
  };

  struct Node: BaseNode {
    T value_;
    Node() : BaseNode(), value_() {}
    explicit Node(const T& value) : BaseNode(), value_(value) {}
    template<typename... Args>
    Node(Node* prev, Node* next, Args&... args) : BaseNode(prev, next), value_(T(args...)) {}
  };

  size_t size_;
  BaseNode fakenode;

  using AllocTraits = std::allocator_traits<Alloc>;
  using NodeAlloc = typename AllocTraits::template rebind_alloc<Node>;
  using NodeTraits = std::allocator_traits<NodeAlloc>;
  [[no_unique_address]] NodeAlloc alloc_;

  void clear_list() {
    Node* it = fakenode.next_->next_;
    while (it != fakenode.next_) {
      NodeTraits::destroy(alloc_, it->prev_);
      NodeTraits::deallocate(alloc_, it->prev_, 1);
      it = it->next_;
    }
  }

  void relink_nodes(Node*& newnode) {
    newnode->next_ = static_cast<Node*>(&fakenode);
    newnode->prev_ = fakenode.prev_;
    fakenode.prev_->next_ = newnode;
    fakenode.prev_ = newnode;
  }

 public:
  template <bool is_const>
  class iterator_t;
  using iterator = iterator_t<false>;
  using const_iterator = iterator_t<true>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

  size_t size() const noexcept { return size_; }
  List() noexcept : size_(0), fakenode(static_cast<Node*>(&fakenode),
                                       static_cast<Node*>(&fakenode)), alloc_() {}
  List(const Alloc& alloc) noexcept : size_(0), fakenode(static_cast<Node*>(&fakenode),
                                                         static_cast<Node*>(&fakenode)), alloc_(alloc) {}

  void insert(const_iterator iter, const T& value) {
    Node* newnode;
    newnode = NodeTraits::allocate(alloc_, 1);
    try {
      NodeTraits::construct(alloc_, newnode, iter.pointer_to_node_->prev_, iter.pointer_to_node_, value);
    } catch(...) {
      NodeTraits::deallocate(alloc_, newnode, 1);
      throw;
    }
    iter.pointer_to_node_->prev_->next_ = newnode;
    iter.pointer_to_node_->prev_ = newnode;
    ++size_;
  }

  void erase(const_iterator iter) {
    Node* to_delete = iter.pointer_to_node_;
    to_delete->prev_->next_ = to_delete->next_;
    to_delete->next_->prev_ = to_delete->prev_;
    NodeTraits::destroy(alloc_, to_delete);
    NodeTraits::deallocate(alloc_, to_delete, 1);
    --size_;
  }

  void push_back(const T& value) {
    insert(end(), value);
  }
  void push_front(const T& value) {
    insert(begin(), value);
  }
  void pop_front() {
    erase(begin());
  }
  void pop_back() {
    erase(--end());
  }

  template<class... Args>
  void emplace_back(Args&&... args) {
    Node* newnode;
    newnode = NodeTraits::allocate(alloc_, 1);
    try {
      NodeTraits::construct(alloc_, newnode, std::forward<Args>(args)...);
    } catch(...) {
      NodeTraits::deallocate(alloc_, newnode, 1);
      throw;
    }
    relink_nodes(newnode);
    ++size_;
  }

  List(size_t count): size_(count), fakenode(static_cast<Node*>(&fakenode),
                                             static_cast<Node*>(&fakenode)), alloc_() {
    try {
      for (size_t i = 1; i <= count; ++i) {
        Node* newnode;
        newnode = NodeTraits::allocate(alloc_, 1);
        try {
          NodeTraits::construct(alloc_, newnode);
        } catch (...) {
          NodeTraits::deallocate(alloc_, newnode, 1);
          throw;
        }
        relink_nodes(newnode);
      }
    } catch(...) {
      clear_list();
      throw;
    }
  }

  List(size_t count, const T& value): size_(0), fakenode(static_cast<Node*>(&fakenode),
                                                         static_cast<Node*>(&fakenode)), alloc_() {
    try {
      for (size_t i = 1; i <= count; ++i) {
        push_back(value);
      }
    } catch(...) {
      clear_list();
      throw;
    }
  }

  List(size_t count, const Alloc& alloc): size_(count), fakenode(static_cast<Node*>(&fakenode),
                                                                 static_cast<Node*>(&fakenode)), alloc_(alloc) {
    try {
      for (size_t i = 1; i <= count; ++i) {
        Node *newnode;
        newnode = NodeTraits::allocate(alloc_, 1);
        try {
          NodeTraits::construct(alloc_, newnode);
        } catch (...) {
          NodeTraits::deallocate(alloc_, newnode, 1);
          throw;
        }
        relink_nodes(newnode);
      }
    } catch(...) {
      clear_list();
      throw;
    }
  }

  List(size_t count, const T& value, const Alloc& alloc): size_(0), fakenode(static_cast<Node*>(&fakenode),
                                                                             static_cast<Node*>(&fakenode)), alloc_(alloc) {
    try {
      for (size_t i = 1; i <= count; ++i) {
        push_back(value);
      }
    } catch(...) {
      clear_list();
      throw;
    }
  }

  List(const List<T, Alloc>& other): size_(0), fakenode(static_cast<Node*>(&fakenode),
                                                        static_cast<Node*>(&fakenode)),
                                      alloc_(NodeTraits::select_on_container_copy_construction(other.alloc_)) {
    Node* it = other.fakenode.next_;
    try {
      while (it != &(other.fakenode)) {
        emplace_back(*it);
        it = it->next_;
      }
    } catch(...) {
      clear_list();
      throw;
    }
  }

  ~List() {
    clear_list();
  }

  List& operator=(const List<T, Alloc>& other) {
    if (alloc_ == other.alloc_ || !std::allocator_traits<Alloc>::propagate_on_container_copy_assignment::value) {
      size_t initial_sz = size_;
      Node* initial_last = fakenode.prev_;
      Node* it = other.fakenode.next_;
      try {
        while (it != &(other.fakenode)) {
          emplace_back(*it);
          it = it->next_;
        }
      } catch(...) {
        Node* iter = fakenode.prev_->prev_;
        while (iter != initial_last->prev_) {
          NodeTraits::destroy(alloc_, iter->next_);
          NodeTraits::deallocate(alloc_, iter->next_, 1);
          iter = iter->prev_;
        }
        fakenode.prev_ = initial_last;
        iter->next_->next_ = static_cast<Node*>(&fakenode);
        size_ = initial_sz;
        throw;
      }
      size_t ex_sz = size_ - other.size_;
      for (size_t i = 1; i <= ex_sz; ++i) {
        pop_front();
      }
      size_ = other.size_;
    } else {
      List<T, Alloc> temp(other);
      std::swap(fakenode.next_->prev_, temp.fakenode.next_->prev_);
      std::swap(fakenode.next_, temp.fakenode.next_);
      std::swap(fakenode.prev_->next_, temp.fakenode.prev_->next_);
      std::swap(fakenode.prev_, temp.fakenode.prev_);
      temp.alloc_ = alloc_;
      alloc_ = other.alloc_;
      temp.size_ = size_;
      size_ = other.size_;
    }
    return *this;
  }

  NodeAlloc& get_allocator() noexcept {
    return alloc_;
  }

  template <bool is_const>
  class iterator_t {
   private:
    using smart_T = std::conditional_t<is_const, const T, T>;
    using smart_T_ref = std::conditional_t<is_const, const T&, T&>;
    using smart_T_ptr = std::conditional_t<is_const, const T*, T*>;

   public:
    Node* pointer_to_node_;
    using iterator_category = std::bidirectional_iterator_tag;
    using difference_type = int;
    using value_type = smart_T;
    using pointer = smart_T_ptr;
    using reference = smart_T_ref;

    iterator_t(const iterator_t& other) = default;
    iterator_t(Node* pointer) : pointer_to_node_(pointer) {}
    iterator_t(const Node* pointer) : pointer_to_node_(const_cast<Node*>(pointer)) {}
    ~iterator_t() = default;

    operator iterator_t<true>() const noexcept {
      return iterator_t<true>(pointer_to_node_);
    }

    iterator_t& operator++() noexcept {
      pointer_to_node_ = pointer_to_node_->next_;
      return *this;
    }

    iterator_t operator++(int) noexcept {
      iterator_t new_it(*this);
      ++(*this);
      return new_it;
    }

    iterator_t& operator--() noexcept {
      pointer_to_node_ = pointer_to_node_->prev_;
      return *this;
    }

    iterator_t operator--(int) noexcept {
      iterator_t new_it(*this);
      --(*this);
      return new_it;
    }

    bool operator==(iterator_t other) const noexcept {
      return pointer_to_node_ == other.pointer_to_node_;
    }

    bool operator!=(iterator_t other) const noexcept {
      return !(*this == other);
    }

    smart_T_ref operator*() const noexcept {
      return pointer_to_node_->value_;
    }
  };

  iterator begin() noexcept {
    return iterator(fakenode.next_);
  }
  iterator end() noexcept {
    return iterator(static_cast<Node*>(&fakenode));
  }

  const_iterator begin() const noexcept {
    return const_iterator(fakenode.next_);
  }
  const_iterator end() const noexcept {
    return const_iterator(static_cast<const Node*>(&fakenode));
  }

  const_iterator cbegin() const noexcept {
    return const_iterator(fakenode.next_);
  }
  const_iterator cend() const noexcept {
    return const_iterator(static_cast<const Node*>(&fakenode));
  }

  std::reverse_iterator<iterator> rbegin() noexcept {
    return std::reverse_iterator(end());
  }
  std::reverse_iterator<iterator> rend() noexcept {
    return std::reverse_iterator(begin());
  }

  std::reverse_iterator<const_iterator> rbegin() const noexcept {
    return std::reverse_iterator(end());
  }
  std::reverse_iterator<const_iterator> rend() const noexcept {
    return std::reverse_iterator(begin());
  }

  std::reverse_iterator<const_iterator> crbegin() const noexcept {
    return std::reverse_iterator(cend());
  }
  std::reverse_iterator<const_iterator> crend() const noexcept {
    return std::reverse_iterator(cbegin());
  }
};