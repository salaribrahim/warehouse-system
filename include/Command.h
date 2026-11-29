/**
 * @file Command.h
 * @brief Command pattern: warehouse actions as objects that can be undone.
 */
#pragma once
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Batch.h"
#include "Date.h"
#include "Inventory.h"

/**
 * @brief The interface of the **Command** pattern (GoF, behavioral).
 *
 * Each warehouse action (receive, ship) is an object that knows how to do
 * itself and how to reverse itself. CommandHistory stores executed commands,
 * so the last action can always be undone.
 */
class Command {
public:
    virtual ~Command() = default;

    /// @brief Performs the action.
    virtual void execute() = 0;
    /**
     * @brief Reverses the action.
     * @throws std::logic_error if the command was never executed
     */
    virtual void undo() = 0;
    /// @brief Short description, e.g. "Receive 30 x Milk".
    virtual std::string description() const = 0;
};

/// @brief Receives a new batch of a product. Undo removes exactly that batch.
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

/// @brief Ships a quantity of a product. Undo puts the same batches back.
class ShipCommand : public Command {
public:
    ShipCommand(Inventory& inventory, int productId, int quantity);

    void execute() override;
    void undo() override;
    std::string description() const override;

    /// @brief What was taken from each batch (empty before execute()).
    const std::vector<Batch>& taken() const { return taken_; }

private:
    Inventory& inventory_;
    int productId_;
    int quantity_;
    std::vector<Batch> taken_;  // remembered so undo can put the same batches back
};

/// @brief Runs commands and keeps them, newest last, so they can be undone in reverse order.
class CommandHistory {
public:
    /**
     * @brief Executes the command and stores it if it succeeded.
     * @throws whatever the command throws; a failed command is not stored
     */
    void run(std::unique_ptr<Command> command);

    bool canUndo() const { return !done_.empty(); }       ///< True if there is something to undo
    std::size_t size() const { return done_.size(); }     ///< Number of stored commands

    /**
     * @brief Undoes the most recent command.
     * @return Its description, e.g. "Ship 5 x Milk"
     * @throws std::logic_error if there is nothing to undo
     */
    std::string undo();

private:
    std::vector<std::unique_ptr<Command>> done_;
};
