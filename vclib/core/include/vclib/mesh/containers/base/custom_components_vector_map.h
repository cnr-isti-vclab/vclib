// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_MESH_CONTAINERS_BASE_CUSTOM_COMPONENTS_VECTOR_MAP_H
#define VCL_MESH_CONTAINERS_BASE_CUSTOM_COMPONENTS_VECTOR_MAP_H

#include <vclib/mesh/exceptions.h>

#include <vclib/base.h>
#include <vclib/space/core/vector/contiguous_bool_vector.h>

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <istream>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace vcl::mesh::detail {

/**
 * @brief Underlying contiguous storage container for a custom component column
 * of type `T`.
 *
 * Uses `std::vector<T>` for all types except `bool`, where
 * `vcl::ContiguousBoolVector` is used so that elements remain contiguous in
 * memory with true `bool&` references and `bool*` data pointers.
 */
template<typename T>
using CustomComponentStorageVector = std::conditional_t<
    std::is_same_v<std::remove_const_t<T>, bool>,
    ContiguousBoolVector,
    std::vector<std::remove_const_t<T>>>;

/**
 * @brief Transparent hash functor enabling heterogeneous `std::string_view`
 * lookups in `std::unordered_map<std::string, ...>` without temporary
 * `std::string` allocations.
 */
struct TransparentStringHash
{
    using is_transparent = void;

    std::size_t operator()(std::string_view sv) const noexcept
    {
        return std::hash<std::string_view> {}(sv);
    }

    std::size_t operator()(const std::string& s) const noexcept
    {
        return std::hash<std::string_view> {}(s);
    }

    std::size_t operator()(const char* s) const noexcept
    {
        return std::hash<std::string_view> {}(s);
    }
};

/**
 * @brief Type-erased column interface for a single per-element custom
 * component stored in `CustomComponentsVectorMap`.
 *
 * Type erasure happens at the column level rather than per element, keeping all
 * values of a custom component in a single contiguous typed array.
 */
class AbstractCustomComponentVector
{
public:
    virtual ~AbstractCustomComponentVector() = default;

    virtual std::type_index type() const noexcept = 0;

    virtual std::unique_ptr<AbstractCustomComponentVector> clone() const = 0;

    virtual void reserve(std::size_t size) = 0;

    virtual void resize(std::size_t size) = 0;

    virtual void swapElements(std::size_t i, std::size_t j) = 0;

    virtual void compact(const std::vector<uint32_t>& newIndices) = 0;

    virtual void compact(const std::vector<uint64_t>& newIndices) = 0;

    virtual void copyElementFrom(
        std::size_t                          thisPos,
        const AbstractCustomComponentVector& other,
        std::size_t                          otherPos) = 0;

    virtual void appendFrom(
        const AbstractCustomComponentVector& other,
        std::size_t                          thisOffset,
        std::size_t                          otherCount) = 0;
};

/**
 * @brief Concrete contiguous column storing all values of a custom component
 * of type `T`.
 *
 * @tparam T: The element value type of the custom component.
 */
template<typename T>
class CustomComponentVector final : public AbstractCustomComponentVector
{
    using StorageType = CustomComponentStorageVector<T>;

    StorageType mVec;

public:
    explicit CustomComponentVector(std::size_t size = 0) : mVec(size) {}

    explicit CustomComponentVector(StorageType&& vec) noexcept :
            mVec(std::move(vec))
    {
    }

    StorageType& vec() noexcept { return mVec; }

    const StorageType& vec() const noexcept { return mVec; }

    std::type_index type() const noexcept override { return typeid(T); }

    std::unique_ptr<AbstractCustomComponentVector> clone() const override
    {
        return std::make_unique<CustomComponentVector<T>>(*this);
    }

    void reserve(std::size_t size) override { mVec.reserve(size); }

    void resize(std::size_t size) override { mVec.resize(size); }

    void swapElements(std::size_t i, std::size_t j) override
    {
        using std::swap;
        swap(mVec[i], mVec[j]);
    }

    void compact(const std::vector<uint32_t>& newIndices) override
    {
        compactVector(mVec, newIndices);
    }

    void compact(const std::vector<uint64_t>& newIndices) override
    {
        compactVector(mVec, newIndices);
    }

    void copyElementFrom(
        std::size_t                          thisPos,
        const AbstractCustomComponentVector& other,
        std::size_t                          otherPos) override
    {
        assert(other.type() == typeid(T));
        const auto& otherTyped =
            static_cast<const CustomComponentVector<T>&>(other);
        mVec[thisPos] = otherTyped.mVec[otherPos];
    }

    void appendFrom(
        const AbstractCustomComponentVector& other,
        std::size_t                          thisOffset,
        std::size_t                          otherCount) override
    {
        assert(other.type() == typeid(T));
        if (otherCount == 0) {
            return;
        }
        const auto& otherTyped =
            static_cast<const CustomComponentVector<T>&>(other);
        assert(thisOffset + otherCount <= mVec.size());
        assert(otherCount <= otherTyped.mVec.size());
        std::copy_n(
            otherTyped.mVec.begin(),
            otherCount,
            mVec.begin() + static_cast<std::ptrdiff_t>(thisOffset));
    }
};

/**
 * @brief The CustomComponentsVectorMap class stores a map of contiguous typed
 * vectors for per-element custom components.
 *
 * Each custom component column has two main properties:
 * - component name: a unique `std::string` that identifies the column;
 * - component type: the C++ type of the component, known at compile time when
 *   accessed.
 *
 * Internally, each custom component is stored in a heap-allocated type-erased
 * column (`CustomComponentVector<T>`) backed by a single contiguous
 * `std::vector<T>` (or `vcl::ContiguousBoolVector` for `bool`). Type erasure
 * therefore incurs no per-element boxing overhead, preserves SoA cache
 * locality, and keeps column addresses stable across container resizes and
 * reallocations.
 *
 * @note This class is templated over a boolean value that enables the
 * functionalities of the class. If a `CustomComponentsVectorMap<false>` is
 * instantiated, no memory will be used by the instance of the class, and no
 * member functions will be available.
 *
 * @tparam HasCustomComponent: A boolean value that enables the functionalities
 * of the class.
 */
template<bool HasCustomComponent>
class CustomComponentsVectorMap
{
public:
    void clear() {}

    void reserve(std::size_t) {}

    void resize(std::size_t) {}

    template<typename Index>
    void compact(const std::vector<Index>&)
    {
    }

    void swapCustomComponents(std::size_t, std::size_t) {}

    void swap(CustomComponentsVectorMap&) noexcept {}

    friend void swap(
        CustomComponentsVectorMap&,
        CustomComponentsVectorMap&) noexcept
    {
    }

    template<typename Other>
    void append(const Other&, std::size_t, std::size_t)
    {
    }

    template<typename Other>
    void importSameCustomComponentFrom(
        std::size_t,
        std::size_t,
        std::string_view,
        const Other&)
    {
    }

    std::vector<std::string> allComponentNames() const { return {}; }

    template<typename CompType>
    void serializeCustomComponentsOfType(std::ostream&) const
    {
    }

    template<typename CompType>
    void deserializeCustomComponentsOfType(std::istream&)
    {
    }
};

template<>
class CustomComponentsVectorMap<true>
{
    using MapType = std::unordered_map<
        std::string,
        std::unique_ptr<AbstractCustomComponentVector>,
        TransparentStringHash,
        std::equal_to<>>;

    // Maps each custom component name to its type-erased contiguous column.
    MapType mMap;

public:
    /**
     * @brief Default constructor. Creates an empty map of custom components.
     */
    CustomComponentsVectorMap() = default;

    /**
     * @brief Copy constructor. Deep copies all custom component columns.
     */
    CustomComponentsVectorMap(const CustomComponentsVectorMap& other)
    {
        mMap.reserve(other.mMap.size());
        for (const auto& [name, col] : other.mMap) {
            mMap.emplace(name, col->clone());
        }
    }

    /**
     * @brief Move constructor. Transfers ownership of all columns in O(1) time.
     */
    CustomComponentsVectorMap(CustomComponentsVectorMap&&) noexcept = default;

    /**
     * @brief Copy and move assignment operator (copy-and-swap idiom).
     */
    CustomComponentsVectorMap& operator=(
        CustomComponentsVectorMap other) noexcept
    {
        swap(other);
        return *this;
    }

    /**
     * @brief Removes all custom component columns stored in this map.
     */
    void clear() { mMap.clear(); }

    /**
     * @brief Swaps the contents of this CustomComponentsVectorMap with another.
     * @param[in,out] other: The other CustomComponentsVectorMap.
     */
    void swap(CustomComponentsVectorMap& other) noexcept
    {
        using std::swap;
        swap(mMap, other.mMap);
    }

    friend void swap(
        CustomComponentsVectorMap& a,
        CustomComponentsVectorMap& b) noexcept
    {
        a.swap(b);
    }

    /**
     * @brief For each custom component column, reserves the given capacity.
     * @param[in] size: the capacity to reserve for each custom component
     * column.
     */
    void reserve(std::size_t size)
    {
        for (auto& [name, col] : mMap) {
            col->reserve(size);
        }
    }

    /**
     * @brief For each custom component column, resizes the column to the given
     * size, default-initializing any newly added elements.
     * @param[in] size: the new size for each custom component column.
     */
    void resize(std::size_t size)
    {
        for (auto& [name, col] : mMap) {
            col->resize(size);
        }
    }

    /**
     * @brief Compacts each custom component column according to the given
     * indices.
     *
     * All indices of `newIndices` with value `NULL_INDEX<Index>` are considered
     * deleted and removed. Surviving entries are compacted and each column is
     * resized to the compacted element count.
     *
     * @param[in] newIndices: mapping from old element indices to new element
     * indices, or `NULL_INDEX<Index>` for deleted elements.
     */
    template<typename Index>
    void compact(const std::vector<Index>& newIndices)
    {
        if (mMap.empty()) {
            return;
        }
        if constexpr (
            std::is_same_v<Index, uint32_t> ||
            std::is_same_v<Index, uint64_t>) {
            for (auto& [name, col] : mMap) {
                col->compact(newIndices);
            }
        }
        else if constexpr (sizeof(Index) <= sizeof(uint32_t)) {
            std::vector<uint32_t> converted(newIndices.size());
            for (std::size_t i = 0; i < newIndices.size(); ++i) {
                converted[i] = newIndices[i] == NULL_INDEX<Index> ?
                                   NULL_INDEX<uint32_t> :
                                   static_cast<uint32_t>(newIndices[i]);
            }
            for (auto& [name, col] : mMap) {
                col->compact(converted);
            }
        }
        else {
            std::vector<uint64_t> converted(newIndices.size());
            for (std::size_t i = 0; i < newIndices.size(); ++i) {
                converted[i] = newIndices[i] == NULL_INDEX<Index> ?
                                   NULL_INDEX<uint64_t> :
                                   static_cast<uint64_t>(newIndices[i]);
            }
            for (auto& [name, col] : mMap) {
                col->compact(converted);
            }
        }
    }

    void swapCustomComponents(std::size_t i, std::size_t j)
    {
        for (auto& [name, col] : mMap) {
            col->swapElements(i, j);
        }
    }

    /**
     * @brief Adds a new contiguous column of custom components having the given
     * size, name, and type `CompType`.
     *
     * Data is value-initialized (`CompType()`).
     *
     * @note If a custom component with the same name already exists, it is
     * replaced, regardless of its previous type.
     *
     * @tparam CompType: the type of the newly added custom component.
     * @param[in] name: the unique name of the custom component.
     * @param[in] size: the initial size of the custom component column.
     */
    template<typename CompType>
    void addNewComponent(const std::string& name, std::size_t size)
    {
        mMap.insert_or_assign(
            name, std::make_unique<CustomComponentVector<CompType>>(size));
    }

    /**
     * @brief Deletes the custom component column with the given name.
     * Does nothing if the component does not exist.
     * @param[in] name: the name of the custom component column to delete.
     */
    void deleteComponent(std::string_view name)
    {
        auto it = mMap.find(name);
        if (it != mMap.end()) {
            mMap.erase(it);
        }
    }

    /**
     * @brief Asserts that the `compName` component exists.
     * @param[in] compName: the name of the custom component to check.
     */
    void assertComponentExists(std::string_view compName) const
    {
        (void) (compName);
        assert(mMap.contains(compName));
    }

    /**
     * @brief Returns true if the `compName` component exists.
     * @param[in] compName: the name of the custom component to check.
     * @return true if the `compName` component exists.
     */
    bool componentExists(std::string_view compName) const
    {
        return mMap.contains(compName);
    }

    /**
     * @brief Returns a vector of `std::string` containing all custom component
     * names, regardless of their types.
     * @return a vector of all custom component names.
     */
    std::vector<std::string> allComponentNames() const
    {
        std::vector<std::string> names;
        names.reserve(mMap.size());
        for (const auto& [name, col] : mMap) {
            names.push_back(name);
        }
        return names;
    }

    /**
     * @brief Returns true if the type associated with `compName` matches
     * `CompType`.
     *
     * @throws std::out_of_range if `compName` does not exist.
     * @tparam CompType: the type to check.
     * @param[in] compName: the name of the custom component to check.
     * @return true if the stored type equals `CompType`.
     */
    template<typename CompType>
    bool isComponentOfType(std::string_view compName) const
    {
        return findColumn(compName).type() == std::type_index(typeid(CompType));
    }

    /**
     * @brief Returns the `std::type_index` of the custom component having the
     * input name.
     *
     * @throws std::out_of_range if `compName` does not exist.
     * @param[in] compName: the name of the custom component.
     * @return the `std::type_index` of the custom component.
     */
    std::type_index componentType(std::string_view compName) const
    {
        return findColumn(compName).type();
    }

    /**
     * @brief Returns a vector of names of all custom components having type
     * `CompType`.
     *
     * @tparam CompType: the type of the custom components to filter by.
     * @return a vector of matching custom component names.
     */
    template<typename CompType>
    std::vector<std::string> allComponentNamesOfType() const
    {
        std::vector<std::string> names;
        std::type_index          t(typeid(CompType));
        for (const auto& [name, col] : mMap) {
            if (col->type() == t) {
                names.push_back(name);
            }
        }
        return names;
    }

    /**
     * @brief Returns a const reference to the contiguous storage vector of the
     * custom component with the given name and type `CompType`.
     *
     * @throws std::out_of_range if `compName` does not exist.
     * @throws vcl::BadCustomComponentTypeException if `CompType` does not match
     * the stored type.
     *
     * @tparam CompType: the type of the custom component to retrieve.
     * @param[in] compName: the name of the custom component to retrieve.
     * @return a const reference to the underlying typed storage vector.
     */
    template<typename CompType>
    const CustomComponentStorageVector<CompType>& componentVector(
        std::string_view compName) const
    {
        const AbstractCustomComponentVector& col = findColumn(compName);
        checkColumnType<CompType>(col, compName);
        return static_cast<const CustomComponentVector<CompType>&>(col).vec();
    }

    /**
     * @brief Returns a mutable reference to the contiguous storage vector of
     * the custom component with the given name and type `CompType`.
     *
     * @throws std::out_of_range if `compName` does not exist.
     * @throws vcl::BadCustomComponentTypeException if `CompType` does not match
     * the stored type.
     *
     * @tparam CompType: the type of the custom component to retrieve.
     * @param[in] compName: the name of the custom component to retrieve.
     * @return a reference to the underlying typed storage vector.
     */
    template<typename CompType>
    CustomComponentStorageVector<CompType>& componentVector(
        std::string_view compName)
    {
        AbstractCustomComponentVector& col = findColumn(compName);
        checkColumnType<CompType>(col, compName);
        return static_cast<CustomComponentVector<CompType>&>(col).vec();
    }

    void importSameCustomComponentFrom(
        std::size_t                            thisPos,
        std::size_t                            otherPos,
        std::string_view                       compName,
        const CustomComponentsVectorMap<true>& other)
    {
        auto thisIt  = mMap.find(compName);
        auto otherIt = other.mMap.find(compName);
        if (thisIt != mMap.end() && otherIt != other.mMap.end()) {
            if (thisIt->second->type() == otherIt->second->type()) {
                thisIt->second->copyElementFrom(
                    thisPos, *(otherIt->second), otherPos);
            }
        }
    }

    void append(
        const CustomComponentsVectorMap<true>& other,
        std::size_t                            thisOffset,
        std::size_t                            otherCount)
    {
        for (const auto& [name, otherCol] : other.mMap) {
            auto thisIt = mMap.find(name);
            if (thisIt != mMap.end() &&
                thisIt->second->type() == otherCol->type()) {
                thisIt->second->appendFrom(*otherCol, thisOffset, otherCount);
            }
        }
    }

    template<typename CompType>
    void serializeCustomComponentsOfType(std::ostream& os) const
    {
        constexpr uint32_t CCMP_TAG = 0x504D4343; // 'C', 'C', 'M', 'P'
        vcl::serialize(os, CCMP_TAG);
        uint32_t typeSize = static_cast<uint32_t>(sizeof(CompType));
        vcl::serialize(os, typeSize);

        std::vector<std::string> compNames =
            allComponentNamesOfType<CompType>();
        vcl::serialize(os, compNames);
        for (const auto& name : compNames) {
            const auto& v = componentVector<CompType>(name);
            vcl::serialize(os, v);
        }
    }

    template<typename CompType>
    void deserializeCustomComponentsOfType(std::istream& is)
    {
        constexpr uint32_t CCMP_TAG = 0x504D4343;
        uint32_t           tag      = 0;
        vcl::deserialize(is, tag);
        if (tag != CCMP_TAG) {
            throw std::runtime_error(
                "Invalid custom component block magic header");
        }
        uint32_t typeSize = 0;
        vcl::deserialize(is, typeSize);
        if (typeSize != sizeof(CompType)) {
            throw BadCustomComponentTypeException(
                "Custom component type size mismatch during deserialization.");
        }

        std::vector<std::string> compNames;
        vcl::deserialize(is, compNames);
        for (const auto& name : compNames) {
            CustomComponentStorageVector<CompType> v;
            vcl::deserialize(is, v);
            mMap.insert_or_assign(
                name,
                std::make_unique<CustomComponentVector<CompType>>(
                    std::move(v)));
        }
    }

private:
    AbstractCustomComponentVector& findColumn(std::string_view compName)
    {
        auto it = mMap.find(compName);
        if (it == mMap.end()) {
            throw std::out_of_range(
                "Custom component '" + std::string(compName) +
                "' does not exist.");
        }
        return *(it->second);
    }

    const AbstractCustomComponentVector& findColumn(
        std::string_view compName) const
    {
        auto it = mMap.find(compName);
        if (it == mMap.end()) {
            throw std::out_of_range(
                "Custom component '" + std::string(compName) +
                "' does not exist.");
        }
        return *(it->second);
    }

    template<typename CompType>
    static void checkColumnType(
        const AbstractCustomComponentVector& col,
        std::string_view                     compName)
    {
        std::type_index expected(typeid(CompType));
        if (expected != col.type()) {
            throw BadCustomComponentTypeException(
                "Expected type " + std::string(col.type().name()) + " for " +
                std::string(compName) + ", but was " +
                std::string(expected.name()) + ".");
        }
    }
};

} // namespace vcl::mesh::detail

#endif // VCL_MESH_CONTAINERS_BASE_CUSTOM_COMPONENTS_VECTOR_MAP_H
