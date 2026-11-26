#ifndef SRC_HPP
#define SRC_HPP

#include <cstddef>

enum class ReplacementPolicy { kDEFAULT = 0, kFIFO, kLRU, kMRU, kLRU_K };

class PageNode {
  friend class ReplacementManager;

  std::size_t page_id_;
  std::size_t first_;
  std::size_t last_;
  std::size_t count_ = 0;
  std::size_t next_time_ = 0;
  std::size_t *history_;
  PageNode *next_ = nullptr;

  PageNode(std::size_t id, std::size_t time, std::size_t k)
      : page_id_(id), first_(time), last_(time), history_(new std::size_t[k]) {}

  ~PageNode() { delete[] history_; }

  void Record(std::size_t time, std::size_t k) {
    last_ = time;
    history_[next_time_] = time;
    next_time_ = (next_time_ + 1 == k) ? 0 : next_time_ + 1;
    if (count_ < k) ++count_;
  }
};

class ReplacementManager {
public:
  constexpr static std::size_t npos = static_cast<std::size_t>(-1);

  ReplacementManager() = delete;
  ReplacementManager(std::size_t max_size, std::size_t k,
                     ReplacementPolicy default_policy)
      : max_size_(max_size), k_(k == 0 ? 1 : k), policy_(default_policy) {}

  ReplacementManager(const ReplacementManager &) = delete;
  ReplacementManager &operator=(const ReplacementManager &) = delete;

  ~ReplacementManager() {
    while (head_) {
      PageNode *next = head_->next_;
      delete head_;
      head_ = next;
    }
  }

  void SwitchDefaultPolicy(ReplacementPolicy default_policy) {
    policy_ = default_policy;
  }

  void Visit(std::size_t page_id, std::size_t &evict_id,
             ReplacementPolicy policy = ReplacementPolicy::kDEFAULT) {
    evict_id = npos;
    for (PageNode *page = head_; page; page = page->next_) {
      if (page->page_id_ == page_id) {
        page->Record(++clock_, k_);
        return;
      }
    }
    if (max_size_ == 0) return;
    if (Full()) {
      evict_id = TryEvict(policy);
      RemovePage(evict_id);
    }
    PageNode *page = new PageNode(page_id, ++clock_, k_);
    page->Record(clock_, k_);
    page->next_ = head_;
    head_ = page;
    ++size_;
  }

  bool RemovePage(std::size_t page_id) {
    PageNode **link = &head_;
    while (*link) {
      if ((*link)->page_id_ == page_id) {
        PageNode *page = *link;
        *link = page->next_;
        delete page;
        --size_;
        return true;
      }
      link = &(*link)->next_;
    }
    return false;
  }

  [[nodiscard]] std::size_t TryEvict(
      ReplacementPolicy policy = ReplacementPolicy::kDEFAULT) const {
    if (!Full() || !head_) return npos;
    if (policy == ReplacementPolicy::kDEFAULT) policy = policy_;
    const PageNode *best = head_;
    for (const PageNode *page = head_->next_; page; page = page->next_) {
      bool earlier = false;
      switch (policy) {
      case ReplacementPolicy::kFIFO:
        earlier = page->first_ < best->first_;
        break;
      case ReplacementPolicy::kLRU:
        earlier = page->last_ < best->last_;
        break;
      case ReplacementPolicy::kMRU:
        earlier = page->last_ > best->last_;
        break;
      case ReplacementPolicy::kLRU_K:
        if ((page->count_ < k_) != (best->count_ < k_)) {
          earlier = page->count_ < k_;
        } else if (page->count_ < k_) {
          earlier = page->first_ < best->first_;
        } else {
          // Once full, the next write slot holds the kth most recent visit.
          earlier = page->history_[page->next_time_] <
                    best->history_[best->next_time_];
        }
        break;
      default:
        break;
      }
      if (earlier) best = page;
    }
    return best->page_id_;
  }

  [[nodiscard]] bool Empty() const { return size_ == 0; }
  [[nodiscard]] bool Full() const { return size_ == max_size_; }
  [[nodiscard]] std::size_t Size() const { return size_; }

private:
  std::size_t max_size_;
  std::size_t k_;
  ReplacementPolicy policy_;
  std::size_t size_ = 0;
  std::size_t clock_ = 0;
  PageNode *head_ = nullptr;
};

#endif
