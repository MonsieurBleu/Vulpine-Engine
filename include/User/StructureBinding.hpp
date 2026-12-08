#pragma  once

#include <Utils.hpp>
#include <AssetManagerUtils.hpp>

#include <iostream>
#include <unordered_set>
#include <unordered_map>
#include <functional>

#include <memory>

template<auto Member>
constexpr std::string_view memberName() {
    std::string_view s = __PRETTY_FUNCTION__;
    auto end   = s.rfind(']');
    auto start = s.rfind("::", end) + 2;
    return s.substr(start, end - start);
}

template <typename Operator>
struct VulpineBind
{
    struct Node;

    class Iterator;

    struct Branching
    {
        std::function<Iterator(void*)> toChild;
        Node *type;
    };

    static inline std::unordered_map<std::string_view, Node> structures;
    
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
            std::shared_ptr<char []> buffer;
            void *data = nullptr;
            Node *node = nullptr;

        public:

            Iterator(){};
            Iterator(void *data) : data(data){};
            Iterator(std::shared_ptr<char []> buffer) : buffer(buffer), data((void *)buffer.get()){};

            template<typename  T>
            Iterator(T *data) : data((void*)data), node(&structures[type_name<T>()]){};

            void *getData()
            {
                return buffer ? buffer.get() : data;
            };

            const Node *getNode() const
            {
                return node;
            }

            const Node *operator->(){return node;};

            operator bool()
            {
                return node != nullptr and (buffer ? buffer.get() : data) != nullptr;
            };

            Iterator branch(const char *name) const
            {
                auto elem = node->branches.find(name);

                if(elem == node->branches.end())
                {
                    ERROR_MESSAGE("VulpineBind critical error : Can't find branch '", name, "' for type '", node->name.data(), "'!")
                    return Iterator();
                }

                Iterator i = elem->second.toChild(data);
                i.node = elem->second.type;

                return i;
            }
    };

    template<typename Base>
    struct Binder
    {
        Node &node;
        Binder(const Operator &op) : node(structures[type_name<Base>()] = Node(op, type_name<Base>()))
        {}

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
            b.toChild = [](void* obj)
            {
                return Iterator((void *)&(static_cast<Base*>(obj)->*T));
            };

            return *this;
        };

        template<typename  T>
        Binder<Base> & virtualMember(const char *name, std::function<T(Base *)> f)
        {
            auto &b = node.branches[name];
            b.type = &structures[type_name<T>()],
            b.toChild = [f](void* obj)
            {
                auto b = std::shared_ptr<char[]>(new char[sizeof(T)]);
                *((T*)b.get()) = f((Base *)obj);

                return Iterator(b);
            };

            return *this;
        };

    };
};

class IO_Operator
{
    
};

struct FlagOperator
{
    bool isUnary = false;

    std::function<bool(void *)> as_bool = [](void *){return false;};
    std::function<int(void *)> as_int = [](void *){return 0;};
    std::function<float(void *)> as_float = [](void *){return 0.;};
    
    std::function<glm::vec2(void *)> as_vec2 = [](void *){return glm::vec2(0);};
    std::function<glm::vec3(void *)> as_vec3 = [](void *){return glm::vec3(0);};
    std::function<glm::quat(void *)> as_quat = [](void *){return glm::quat(1, 0, 0, 0);};
    
    std::function<std::string(void *)> as_string = [](void *){return "";};

    template<typename T> T as();
};

struct FlagTranslate
{
    FlagTranslate(VulpineBind<FlagOperator>::Iterator i) : i(i){};
    VulpineBind<FlagOperator>::Iterator i;

    operator bool(){return i->as_bool(i.getData());};
    operator int(){return i->as_int(i.getData());};
    operator float(){return i->as_float(i.getData());};
   
    operator glm::vec2(){return i->as_vec2(i.getData());};
    operator glm::vec3(){return i->as_vec3(i.getData());};
    operator glm::quat(){return i->as_quat(i.getData());};

    operator std::string(){return i->as_string(i.getData());};
};