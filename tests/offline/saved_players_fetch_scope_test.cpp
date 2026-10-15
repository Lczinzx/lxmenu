#include "../../src/game/backend/SavedPlayersFetchScope.hpp"
#include <iostream>
#include <stdexcept>

void check(bool ok, const char* label)
{
    if (!ok) throw std::runtime_error(label);
    std::cout << "PASS " << label << '\n';
}

int main()
{
    using YimMenu::SavedPlayersFetchScope;
    bool fetching = false;
    {
        SavedPlayersFetchScope fetch(fetching);
        check(static_cast<bool>(fetch) && fetching, "fetch scope acquires idle operation");
        // No buckets: destruction must still release the operation.
    }
    check(!fetching, "empty saved-player list releases busy flag");

    int queries = 0, blocked = 0;
    {
        SavedPlayersFetchScope fetch(fetching);
        for (int bucket = 0; bucket < 3; ++bucket)
        {
            ++queries;
            // Model another script fiber attempting a request during Yield.
            {
                SavedPlayersFetchScope nested(fetching);
                if (!nested) ++blocked;
            }
            check(fetching, "yield between batches keeps original fetch ownership");
        }
        check(queries == 3 && blocked == 3, "all batches reject overlapping manual or automatic fetches");
    }
    check(!fetching, "final batch completion releases operation once");

    try
    {
        SavedPlayersFetchScope fetch(fetching);
        throw std::runtime_error("failed query");
    }
    catch (const std::runtime_error&) {}
    check(!fetching, "failed query exception releases busy flag");

    const auto failToStart = [&] {
        SavedPlayersFetchScope fetch(fetching);
        return;
    };
    failToStart();
    check(!fetching, "missing provider or other early return releases busy flag");
}
