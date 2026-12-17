#pragma  once

#include <Utils.hpp>
#include <AssetManagerUtils.hpp>

#include <iostream>
#include <unordered_set>
#include <unordered_map>
#include <functional>

#include <memory>
#include <new>
#include <cstring>
#include <type_traits>

template<auto Member>
constexpr std::string_view memberName() {
    std::string_view s = __PRETTY_FUNCTION__;
    auto end   = s.rfind(']');
    auto start = s.rfind("::", end) + 2;
    return s.substr(start, end - start);
}

// Just FYI, 16 makes it so that virtual members can't return strings and such
// I tested and moving it up to 64 bytes doesn't really affect performance at all, but beyond it starts costing a bit
constexpr std::size_t VIRTUAL_MEMBER_SIZE = 16;

template <typename Operator>
struct VulpineBind
{
    struct Node;

    class Iterator;

    struct Branching
    {
        enum Kind : uint8_t {DIRECT, POINTER, VIRTUAL};

        std::function<Iterator(void*)> toChild;
        Node *type;
        Kind kind = DIRECT;
    };

    static inline std::unordered_map<std::string_view, Node> structures;
    static inline std::unordered_set<std::string> names;

    static std::string_view intern(std::string_view name)
    {
        return *names.emplace(name).first;
    }
    
    struct Node : public Operator
    {
        Node(){};
        Node(const Operator &op, const std::string_view &name) : Operator(op), name(name){};
        // std::size_t typeID;
        std::string_view name;
        std::unordered_map<std::string_view, Branching> branches;
    };

    class Iterator 
    {
        template<typename Base> friend struct Binder;

        protected:
            // std::shared_ptr<char []> buffer;
            bool usingBuffer = false;
            alignas(16) unsigned char buffer[VIRTUAL_MEMBER_SIZE];
            void *data = nullptr;
            Node *node = nullptr;
            void (*copyBuffer)(void *, const void *) = nullptr;
            void (*destroyBuffer)(void *) = nullptr;

            void assign(const Iterator &o)
            {
                usingBuffer = o.usingBuffer;
                node = o.node;
                copyBuffer = o.copyBuffer;
                destroyBuffer = o.destroyBuffer;
                data = usingBuffer ? buffer : o.data;
                if(copyBuffer)
                    copyBuffer(buffer, o.buffer);
                else if(usingBuffer)
                    std::memcpy(buffer, o.buffer, sizeof(buffer));
            }

            void release()
            {
                if(destroyBuffer)
                    destroyBuffer(buffer);
                destroyBuffer = nullptr;
                copyBuffer = nullptr;
            }

        public:

            Iterator(){};
            Iterator(const Iterator &o){assign(o);};
            Iterator &operator=(const Iterator &o)
            {
                if(this != &o)
                {
                    release();
                    assign(o);
                }
                return *this;
            };
            ~Iterator(){release();};

            template<typename T>
            void manageBuffer()
            {
                if constexpr (!std::is_trivially_copyable_v<T>)
                {
                    copyBuffer = [](void *dst, const void *src){new (dst) T(*(const T *)src);};
                    destroyBuffer = [](void *p){((T *)p)->~T();};
                }
            }
            Iterator(void *data) : data(data){};
            Iterator(bool usingBuffer) : usingBuffer(usingBuffer), data(usingBuffer ? buffer : nullptr){};
            // Iterator(std::shared_ptr<char []> buffer) : buffer(buffer), data((void *)buffer.get()){};

            template<typename  T>
            Iterator(T *data) : data((void*)data)
            {
                auto elem = structures.find(type_name<T>());
                node = elem == structures.end() ? nullptr : &elem->second;
            };

            void *getData()
            {
                return usingBuffer ? buffer : data;
            };

            const Node *getNode() const
            {
                return node;
            }

            void setNode(Node *n){node = n;};

            const Node *operator->(){return node;};

            operator bool()
            {
                return node != nullptr and (usingBuffer ? buffer : data) != nullptr;
            };

            Iterator branch(const char *name) const
            {
                auto elem = node->branches.find(name);

                if(elem == node->branches.end())
                {
                    ERROR_MESSAGE("VulpineBind critical error : Can't find branch '", name, "' for type '", std::string(node->name), "'!")
                    return Iterator();
                }

                Iterator i = elem->second.toChild(usingBuffer ? (void *)buffer : data);
                i.node = elem->second.type;

                return i;
            }
    };

    template<typename Base>
    struct Binder
    {
        Node &node;
        Binder() : node(structures[type_name<Base>()]){node.name = type_name<Base>();};
        Binder(const Operator &op) : Binder()
        {
            static_cast<Operator &>(node) = op;
        }

        template<auto T>
        Binder<Base> & member()
        {
            /*
                Devious little trick to extract  type of the member pointer.

                Nullptr will not be referenced here, the compiler will
                simply anwser the *hypothetical* question of what would 
                be the decltype of this *hypothetical* referencing.
            */
            std::string_view typeName = type_name<decltype(((Base *)0)->*T)>();
            typeName.remove_suffix(2); // remove the " &" that this trick always create

            auto &b = node.branches[memberName<T>()];
            b.type = &structures[typeName];
            b.kind = Branching::DIRECT;
            b.toChild = [](void* obj)
            {
                return Iterator((void *)&(static_cast<Base*>(obj)->*T));
            };

            return *this;
        };

        template<typename T>
        Binder<Base> & member(std::string_view name, std::function<T*(Base*)> f)
        {
            auto &b = node.branches[intern(name)];
            b.type = &structures[type_name<T>()];
            b.kind = Branching::POINTER;
            b.toChild = [f](void* obj)
            {
                return (void *)f((Base*)obj);
            };

            return *this;
        };


        template<typename  T>
        Binder<Base> & virtualMember(std::string_view name, std::function<T(Base *)> f)
        {
            static_assert(sizeof(T) <= VIRTUAL_MEMBER_SIZE, "virtual member type larger than VIRTUAL_MEMBER_SIZE");
            auto &b = node.branches[intern(name)];
            b.type = &structures[type_name<T>()],
            b.kind = Branching::VIRTUAL;
            b.toChild = [f](void* obj)
            {
                Iterator i(true);
                new (i.getData()) T(f((Base *)obj));
                i.template manageBuffer<T>();
                return i;
            };

            return *this;
        };

    };
};

class IO_Operator
{
    
};
