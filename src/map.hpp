/**
* implement a container like std::map
*/
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

// only for std::less<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<
   class Key,
   class T,
   class Compare = std::less <Key>
   > class map {
  public:
   struct Node; // forward declaration for iterators
   typedef pair<const Key, T> value_type;
   class const_iterator;
   class iterator {
      private:
       map *owner = nullptr;
       Node *ptr = nullptr;
      public:
       friend class map;
       iterator() = default;
       iterator(map *own, Node *p) : owner(own), ptr(p) {}
       iterator(const iterator &other) = default;

       iterator operator++(int) { iterator tmp(*this); ++(*this); return tmp; }
       iterator &operator++() {
           if (owner == nullptr) throw invalid_iterator();
           if (ptr == nullptr) throw invalid_iterator();
           ptr = owner->successor(ptr);
           return *this;
       }
       iterator operator--(int) { iterator tmp(*this); --(*this); return tmp; }
       iterator &operator--() {
           if (owner == nullptr) throw invalid_iterator();
           if (ptr == nullptr) {
               ptr = owner->max_node(owner->root);
               if (ptr == nullptr) throw invalid_iterator();
               return *this;
           }
           ptr = owner->predecessor(ptr);
           if (ptr == nullptr) throw invalid_iterator();
           return *this;
       }
       value_type &operator*() const { if (ptr == nullptr) throw invalid_iterator(); return ptr->data; }
       bool operator==(const iterator &rhs) const { return owner==rhs.owner && ptr==rhs.ptr; }
       bool operator==(const const_iterator &rhs) const;
       bool operator!=(const iterator &rhs) const { return !(*this==rhs); }
       bool operator!=(const const_iterator &rhs) const;
       value_type *operator->() const noexcept { return &(**this); }
   };
   class const_iterator {
      private:
       const map *owner = nullptr;
       const Node *ptr = nullptr;
      public:
       friend class map;
       const_iterator() = default;
       const_iterator(const map *own, const Node *p) : owner(own), ptr(p) {}
       const_iterator(const const_iterator &other) = default;
       const_iterator(const iterator &other) : owner(other.owner), ptr(other.ptr) {}

       const_iterator operator++(int) { const_iterator tmp(*this); ++(*this); return tmp; }
       const_iterator &operator++() {
           if (owner == nullptr) throw invalid_iterator();
           if (ptr == nullptr) throw invalid_iterator();
           ptr = owner->successor(const_cast<Node*>(ptr));
           return *this;
       }
       const_iterator operator--(int) { const_iterator tmp(*this); --(*this); return tmp; }
       const_iterator &operator--() {
           if (owner == nullptr) throw invalid_iterator();
           if (ptr == nullptr) {
               auto p = owner->max_node(owner->root);
               if (p == nullptr) throw invalid_iterator();
               ptr = p;
               return *this;
           }
           ptr = owner->predecessor(const_cast<Node*>(ptr));
           if (ptr == nullptr) throw invalid_iterator();
           return *this;
       }
       const value_type &operator*() const { if (ptr==nullptr) throw invalid_iterator(); return ptr->data; }
       const value_type *operator->() const noexcept { return &(**this); }
       bool operator==(const const_iterator &rhs) const { return owner==rhs.owner && ptr==rhs.ptr; }
       bool operator!=(const const_iterator &rhs) const { return !(*this==rhs); }
       bool operator==(const iterator &rhs) const { return owner==rhs.owner && ptr==rhs.ptr; }
       bool operator!=(const iterator &rhs) const { return !(*this==rhs); }
   };

   struct Node {
       value_type data;
       Node *left=nullptr,*right=nullptr,*parent=nullptr;
       int height=1;
       Node(const value_type &v, Node* p): data(v), parent(p) {}
   };

   static int h(Node* n){ return n? n->height:0; }
   static void upd(Node* n){ if(n) n->height = 1 + (h(n->left)>h(n->right)?h(n->left):h(n->right)); }
   static int bf(Node* n){ return n? h(n->left)-h(n->right):0; }
   static Node* rotate_right(Node* y){ Node* x=y->left; Node* T2=x->right; x->right=y; y->left=T2; if(T2) T2->parent=y; x->parent=y->parent; y->parent=x; upd(y); upd(x); return x; }
   static Node* rotate_left(Node* x){ Node* y=x->right; Node* T2=y->left; y->left=x; x->right=T2; if(T2) T2->parent=x; y->parent=x->parent; x->parent=y; upd(x); upd(y); return y; }

   Node* rebalance(Node* node){ upd(node); int b=bf(node); if(b>1){ if(bf(node->left)<0) { node->left=rotate_left(node->left); node->left->parent=node; } return rotate_right(node);} else if(b<-1){ if(bf(node->right)>0) { node->right=rotate_right(node->right); node->right->parent=node; } return rotate_left(node);} return node; }

   Node* min_node(Node* n) const { if(!n) return nullptr; while(n->left) n=n->left; return n; }
   Node* max_node(Node* n) const { if(!n) return nullptr; while(n->right) n=n->right; return n; }
   Node* successor(Node* n) const { if(!n) return nullptr; if(n->right){ n=n->right; while(n->left) n=n->left; return n; } Node* p=n->parent; while(p && n==p->right){ n=p; p=p->parent; } return p; }
   Node* predecessor(Node* n) const { if(!n) return nullptr; if(n->left){ n=n->left; while(n->right) n=n->right; return n; } Node* p=n->parent; while(p && n==p->left){ n=p; p=p->parent; } return p; }

   map() : root(nullptr), nsize(0) {}
   map(const map &other) : root(nullptr), nsize(0) { for (auto it = other.cbegin(); it != other.cend(); ++it) insert(*it); }
   map &operator=(const map &other) { if (this==&other) return *this; clear(); for (auto it = other.cbegin(); it != other.cend(); ++it) insert(*it); return *this; }
   ~map() { clear(); }

  private:
   Node *root = nullptr;
   size_t nsize = 0;
   Compare comp;
   Node* find_node(const Key &key) const {
       Node* cur = root;
       while(cur){
           if (comp(key, cur->data.first)) cur=cur->left;
           else if (comp(cur->data.first, key)) cur=cur->right;
           else return cur;
       }
       return nullptr;
   }
   Node* insert_node(Node* node, const value_type &val, Node* parent, bool &inserted, Node* &placed){
       if(!node){ inserted=true; placed=new Node(val,parent); ++nsize; return placed; }
       if (comp(val.first, node->data.first)) node->left = insert_node(node->left,val,node,inserted,placed);
       else if (comp(node->data.first, val.first)) node->right = insert_node(node->right,val,node,inserted,placed);
       else { inserted=false; placed=node; return node; }
       if(node->left) node->left->parent=node;
       if(node->right) node->right->parent=node;
       node = rebalance(node);
       return node;
   }
   Node* erase_node(Node* node, const Key &key, bool &erased){
       if(!node) return nullptr;
       if (comp(key, node->data.first)) {
           node->left = erase_node(node->left,key,erased);
           if(node->left) node->left->parent=node;
       } else if (comp(node->data.first,key)) {
           node->right = erase_node(node->right,key,erased);
           if(node->right) node->right->parent=node;
       } else {
           if(!node->left || !node->right){
               erased = true;
               --nsize;
               Node* child = node->left? node->left: node->right;
               if(child) child->parent=node->parent;
               delete node;
               return child;
           }
           Node* s = min_node(node->right);
           Node* newnode = new Node(s->data, node->parent);
           newnode->left = node->left; if(newnode->left) newnode->left->parent=newnode;
           newnode->right = erase_node(node->right, s->data.first, erased);
           if(newnode->right) newnode->right->parent=newnode;
           delete node;
           node = newnode;
       }
       node = rebalance(node);
       return node;
   }
   void destroy(Node* node){ if(!node) return; destroy(node->left); destroy(node->right); delete node; }
  public:
   T &at(const Key &key) { Node* n = find_node(key); if(!n) throw index_out_of_bound(); return n->data.second; }
   const T &at(const Key &key) const { Node* n = find_node(key); if(!n) throw index_out_of_bound(); return n->data.second; }
   T &operator[](const Key &key) { bool ins=false; Node* placed=nullptr; value_type val(key, T()); root = insert_node(root, val, nullptr, ins, placed); if(root) root->parent=nullptr; return placed->data.second; }
   const T &operator[](const Key &key) const { Node* n = find_node(key); if(!n) throw index_out_of_bound(); return n->data.second; }
   iterator begin() { return iterator(this, min_node(root)); }
   const_iterator cbegin() const { return const_iterator(this, min_node(root)); }
   iterator end() { return iterator(this, nullptr); }
   const_iterator cend() const { return const_iterator(this, nullptr); }
   bool empty() const { return nsize==0; }
   size_t size() const { return nsize; }
   void clear() { destroy(root); root=nullptr; nsize=0; }
   pair<iterator, bool> insert(const value_type &value) { bool ins=false; Node* placed=nullptr; root = insert_node(root, value, nullptr, ins, placed); if(root) root->parent=nullptr; return pair<iterator,bool>( iterator(this, placed), ins ); }
   void erase(iterator pos) { if (pos.owner!=this || pos.ptr==nullptr) throw invalid_iterator(); bool erased=false; root = erase_node(root, pos.ptr->data.first, erased); if(root) root->parent=nullptr; if(!erased) throw invalid_iterator(); }
   size_t count(const Key &key) const { return find_node(key)?1:0; }
   iterator find(const Key &key) { return iterator(this, find_node(key)); }
   const_iterator find(const Key &key) const { return const_iterator(this, find_node(key)); }
};

template<class Key,class T,class Compare>
bool map<Key,T,Compare>::iterator::operator==(const const_iterator &rhs) const { return owner==rhs.owner && ptr==rhs.ptr; }

template<class Key,class T,class Compare>
bool map<Key,T,Compare>::iterator::operator!=(const const_iterator &rhs) const { return !(*this==rhs); }

}

#endif
