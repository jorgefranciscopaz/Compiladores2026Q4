#include "UseCounter.hpp"
#include "Todo.hpp"
#include "TreeWalker.hpp"

namespace tiny
{

    // TODO Step 1: write the class UseCounter here.
    //   - It derives from TreeWalker, so it already visits every node.
    //   - It overrides only the visit() for Ident.
    //   - It keeps the counts in a std::map<std::string, int>.
    class UseCounter final : public TreeWalker
    {
    public:
        using TreeWalker::visit;
        void visit(const Ident &e) override
        {
            counts[e.name]++;
        }

        std::map<std::string, int> counts;
    };

    std::map<std::string, int> countUses([[maybe_unused]] const Program &program)
    {

        UseCounter counter;
        program.accept(counter);
        return counter.counts;
    }

} // namespace tiny
