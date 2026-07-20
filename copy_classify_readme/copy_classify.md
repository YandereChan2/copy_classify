# `Yc::ranges::copy_classify`

在文件 `"copy_classify.h"` 定义

```C++
inline constexpr /*未指明*/ copy_classify = /*未指明*/;
```

调用签名：

```C++
template<std::input_iterator I, std::sentinel_for<I> S, class... Args>
constexpr copy_classify_result<I, /*Os...*/>
    copy_classify(I first, S last, Args... args);                        //(1)

template<std::ranges::input_range R, class... Args>
constexpr copy_classify_result<std::ranges::borrowed_iterator_t<R>, /*Os...*/>
    copy_classify(R&& r, Args... args);                                  //(2)
```

其中 `Os...` 为 `Args...` 中偶数位置（第 0、2、4…个）的类型，即全部输出迭代器的类型。

将输入序列中的每个元素**分类复制**到多个输出序列之一。`args` 按如下形式交替排列：

```plain text
out₁, pred₁, out₂, pred₂, …, outₖ, predₖ [, rest]
```

即每个输出迭代器 `outᵢ` 后紧跟与之配对的谓词 `predᵢ`；若 `sizeof...(Args)` 为奇数，最后一个参数 `rest` 是一个不配对谓词的输出迭代器，充当"其余"分支。

对于 `[first, last)` 中的每个元素 `e`，按声明顺序依次求值 `pred₁(e)`、`pred₂(e)`……并将 `e` 复制到**第一个**满足 `predᵢ(e) == true` 的分支的 `outᵢ` 中；一旦某个分支接受了元素，后续谓词不再求值（短路）。若所有谓词均不满足：

- 存在 `rest` 分支时，元素被复制到 `rest`；
- 否则元素被**丢弃**。

每个元素至多被复制一次——这是多路分类，不是多播。

1) 迭代器-哨位版本。
2) 范围版本，等价于以 `std::ranges::begin(r)`、`std::ranges::end(r)` 调用 (1)。

`copy_classify` 是若干标准复制算法的推广：

|调用形式|行为等价于|
|:-|:-|
|`copy_classify(r, out)`|[`std::ranges::copy`](https://zh.cppreference.com/w/cpp/algorithm/ranges/copy)|
|`copy_classify(r, out, pred)`|[`std::ranges::copy_if`](https://zh.cppreference.com/w/cpp/algorithm/ranges/copy_if)|
|`copy_classify(r, out1, pred, out2)`|[`std::ranges::partition_copy`](https://zh.cppreference.com/w/cpp/algorithm/ranges/partition_copy)|
|`copy_classify(r, out1, pred1, out2, pred2, …)`|k 路分类（标准库没有的那个）|

---

## 参数

|||
|-:|:-|
|`first, last`|要分类的源元素区间|
|`r`|要分类的源元素范围|
|`outᵢ`|第 i 个分支的输出迭代器|
|`predᵢ`|与 `outᵢ` 配对的一元谓词，以 `std::invoke(predᵢ, *first)` 求值|
|`rest`|（可选，参数个数为奇数时的最后一个参数）接收所有未被前面分支接受的元素|

## 类型要求

- `I` 必须满足 [`std::input_iterator`](https://zh.cppreference.com/w/cpp/iterator/input_iterator)，`S` 必须满足 [`std::sentinel_for<I>`](https://zh.cppreference.com/w/cpp/iterator/sentinel_for)
- `R` 必须满足 [`std::ranges::input_range`](https://zh.cppreference.com/w/cpp/ranges/input_range)
- 每个 `outᵢ` 与 `rest` 应可写入 `*first`（即 `*out = *first` 合法）
- 每个 `predᵢ` 应可以 `*first` 调用且结果可按语境转换为 `bool`

> 注意：`Args...` 的"输出-谓词交替"结构通过 `Yc::ranges::details::copy_classify_args` 在概念层面约束：偶数位置参数须为可写入 `*first` 的输出迭代器，奇数位置参数须为可接受 `*first` 的一元谓词。若顺序写反，将导致重载消解失败而非实例化期硬错误。

## 返回值

[`copy_classify_result<I, Os...>`](in_outs_result.md)（即 [`in_outs_result<I, Os...>`](in_outs_result.md)），其中：

||
|:-|
|`.in`|指向源序列末尾的迭代器（与 `last` 相等）|
|`.outs`|`std::tuple<Os...>`，包含每个输出迭代器越过最末写入元素的最终位置，顺序与传入顺序一致|

对于重载 (2)，若 `R` 不是[借用范围 (borrowed_range)](https://zh.cppreference.com/w/cpp/ranges/borrowed_range) 且实参为右值，则 `.in` 的类型为 [`std::ranges::dangling`](https://zh.cppreference.com/w/cpp/ranges/dangling)，以防止悬垂。

## 复杂度

设 N = `ranges::distance(first, last)`，K 为分支数（⌈`sizeof...(Args)` / 2⌉）：

- 恰好 N 次迭代器自增；
- 至多 N·K 次谓词调用（每个元素在命中分支处短路）；
- 至多 N 次赋值（每个元素至多复制一次，被丢弃的元素零次）。

## 备注

- `copy_classify` 是函数对象（niebloid 风格），不参与 ADL，可自由作为回调传递。
- 所有 `args` 按值传入；谓词在算法内部以左值反复调用，因此有状态谓词的状态在整次调用中保持，但最终状态不会被返回。
- 每个元素可能被解引用多于一次（每次谓词求值一次、复制时一次）。对单遍迭代器（如 [`std::istream_iterator`](https://zh.cppreference.com/w/cpp/iterator/istream_iterator)）这是安全的：解引用不会推进流。
- 分支按声明顺序匹配。若某元素同时满足多个谓词，它只会进入**最靠前**的那个分支——把谓词从特殊到一般排列，就像写 `if / else if / else` 一样。事实上，`copy_classify` 就是把你循环里那串 `if / else if / else` + `push_back` 换成了一个表达式。
- 不传任何 `args` 也是合法的：算法仅遍历序列，返回 `{ last, std::tuple<>{} }`。这是"把 `if / else if / else` 全部删掉"的退化情形，也是本设施最快的用法。

---

## 使用示例

```C++
#include "copy_classify.h"
#include <cstdio>
#include <iterator>
#include <vector>

int main()
{
    std::vector<int> src = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    std::vector<int> evens, big, rest;

    auto [in, outs] = Yc::ranges::copy_classify(src,
        std::back_inserter(evens), [](int x) { return x % 2 == 0; },
        std::back_inserter(big),   [](int x) { return x > 5; },
        std::back_inserter(rest));

    auto print = [](const char* name, const std::vector<int>& v)
    {
        std::printf("%s:", name);
        for (int x : v)
        {
            std::printf(" %d", x);
        }
        std::printf("\n");
    };
    print("evens", evens); // 6、8、10 虽然也大于 5，但偶数分支在前
    print("big", big);
    print("rest", rest);
}
```

### 输出

```plain text
evens: 2 4 6 8 10
big: 7 9
rest: 1 3 5
```

---

## 另请参阅

- [`in_outs_result`](in_outs_result.md) / [`copy_classify_result`](in_outs_result.md)
- [`std::ranges::copy`](https://zh.cppreference.com/w/cpp/algorithm/ranges/copy)
- [`std::ranges::copy_if`](https://zh.cppreference.com/w/cpp/algorithm/ranges/copy_if)
- [`std::ranges::partition_copy`](https://zh.cppreference.com/w/cpp/algorithm/ranges/partition_copy)
