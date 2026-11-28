#pragma once
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Batch.h"
#include "Date.h"
#include "Inventory.h"

// ============================================================
//  COMMAND pattern (GoF, behavioral)
//
//  Each warehouse action (receive, ship) is turned into an object
//  that knows how to do itself (execute) and how to reverse itself
//  (undo). A CommandHistory remembers the executed commands, so the
//  last action can always be undone.
// ============================================================
class Command {
public:
    virtual ~Command() = default;

    virtual void execute() = 0;
    virtual void undo() = 0;
    virtual std::string description() const = 0;  // e.g. "Receive 30 x Milk"
};

// Receives a new batch of a product
class ReceiveCommand : public Command {
public:
    ReceiveCommand(Inventory& inventory, int productId, int quantity, const Date& receivedOn,
                   std::optional<Date> expiry = std::nullopt);

    void execute() override;
    void undo() override;
    std::string description() const override;

private:
    Inventory& inventory_;
    int productId_;
    int quantity_;
    Date receivedOn_;
    std::optional<Date> expiry_;
    std::optional<Batch> addedBatch_;  // remembered so undo can remove exactly this batch
};

// Ships a quantity of a product using the inventory's picking strategy
class ShipCommand : public Command {
public:
    ShipCommand(Inventory& inventory, int productId, int quantity);

    void execute() override;
    void undo() override;
    std::string description() const override;

    // What was taken from each batch (empty before execute)
    const std::vector<Batch>& taken() const { return taken_; }

private:
    Inventory& inventory_;
    int productId_;
    int quantity_;
    std::vector<Batch> taken_;  // remembered so undo can put the same batches back
};

// Runs commands and keeps them, newest last, so they can be undone in reverse order
class CommandHistory {
public:
    // Executes the command. Only successful commands are stored.
    void run(std::unique_ptr<Command> command);

    bool canUndo() const { return !done_.empty(); }
    std::size_t size() const { return done_.size(); }

    // Undoes the most recent command and returns its description.
    // Throws std::logic_error if there is nothing to undo.
    std::string undo();

private:
    std::vector<std::unique_ptr<Command>> done_;
};
