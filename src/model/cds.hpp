#pragma once
#include <string>
#include <map>
#include <memory>
#include <initializer_list>
#include <vector>
#include <sstream>

namespace cds
{
    struct Node
    {
        std::string name;
        std::string value;
        std::unique_ptr<std::map<std::string, std::unique_ptr<Node>>> children;
    };
    struct Root
    {
        std::unique_ptr<Node> ptr;
        operator std::unique_ptr<Node> *() { return &ptr; }
        operator const std::unique_ptr<Node> *() const { return &ptr; }
    };
    Root create();                                                                                            // 创建新的目录类型根节点
    void load(std::unique_ptr<Node> *root, const std::string &text);                                          // 通过符合规范的cds格式字符串向传入的节点增加/修改节点数据
    std::string get_cds_tree(const std::unique_ptr<Node> *root);                                              // 通过传入的根节点创建符合cds规范的字符串
    std::unique_ptr<Node> *get_child_by_name(std::unique_ptr<Node> *root_ref, const std::string &name);       // 根据节点名字获取传入根节点的子节点
    std::string fetch(const std::unique_ptr<Node> *root, std::initializer_list<std::string> names);           // 根据传入的字符串数组获取根节点多层下的叶子节点的值
    std::unique_ptr<Node> *fetch_node(std::unique_ptr<Node> *root, std::initializer_list<std::string> names); // 根据传入的字符串数组获取根节点多层下的子节点
    std::vector<std::string> get_children_names(const std::unique_ptr<Node> *node);                           // 根据传入的根节点，列出其下所有子节点的名字
}