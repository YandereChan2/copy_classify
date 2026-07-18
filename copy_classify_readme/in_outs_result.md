# `Yc::ranges::in_outs_result`

在文件 `"copy_classify.h"` 定义

```C++
template<class I, class... Os>
struct in_outs_result;
```

```C++
template<class I, class... Os>
using copy_classify_result = in_outs_result<I, Os...>;
```

`in_outs_result` 是 [`std::ranges::in_out_result`](https://zh.cppreference.com/w/cpp/algorithm/ranges/return_types/in_out_result) 向任意多个输出的推广：一个输入迭代器搭配一组输出迭代器，用作 [`copy_classify`](copy_classify.md) 这类"一进多出"算法的返回类型。

与标准算法返回类型一样，它是聚合体，支持结构化绑定。

## 模板参数

|||
|-:|:-|
|`I`|输入迭代器类型|
|`Os...`|各输出迭代器类型|

## 数据成员

|成员|说明|
|:-|:-|
|`[[no_unique_address]] I in`|输入迭代器的最终位置|
|`std::tuple<Os...> outs`|各输出迭代器的最终位置，顺序与算法的传入顺序一致|

## 成员函数

|||
|:-|:-|
|`operator in_outs_result<I2, O2s...>() const&`|复制 `in` 与 `outs` 并转换到成员类型可互相转换的另一 `in_outs_result` 特化<br>（公开成员函数）|
|`operator in_outs_result<I2, O2s...>() &&`|移动 `in` 与 `outs` 并转换到成员类型可互相转换的另一 `in_outs_result` 特化<br>（公开成员函数）|

转换运算符使得算法内部计算出的具体结果可以隐式转换为声明的返回类型，典型用途是范围重载中把 `in_outs_result<iterator_t<R>, Os...>` 转换为 `in_outs_result<std::ranges::dangling, Os...>`。

## 备注

标准库为每种输出个数单独命名（`in_out_result`、`in_out_out_result`……），到三个输出就停了。`in_outs_result` 用一个 `std::tuple` 一劳永逸——代价是取第 i 个输出要写 `std::get<i>(r.outs)` 而不是 `r.out1`。

## 使用示例

```C++
#include "copy_classify.h"
#include <iterator>
#include <vector>

int main()
{
    std::vector<int> v = {1, 2, 3};
    std::vector<int> a, b;

    Yc::ranges::copy_classify_result<
        std::vector<int>::const_iterator,
        std::back_insert_iterator<std::vector<int>>,
        std::back_insert_iterator<std::vector<int>>>
        r = Yc::ranges::copy_classify(std::as_const(v),
            std::back_inserter(a), [](int x) { return x < 2; },
            std::back_inserter(b));

    auto& [in, outs] = r;
    // in == v.cend()
    // std::get<0>(outs)、std::get<1>(outs) 为两个输出迭代器的最终位置
}
```

## 另请参阅

- [`copy_classify`](copy_classify.md)
- [`std::ranges::in_out_result`](https://zh.cppreference.com/w/cpp/algorithm/ranges/return_types/in_out_result)
