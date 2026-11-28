#include "Command.h"

#include <stdexcept>
#include <utility>

// ----- ReceiveCommand -----

ReceiveCommand::ReceiveCommand(Inventory& inventory, int productId, int quantity,
                               const Date& receivedOn, std::optional<Date> expiry)
    : inventory_(inventory),
      productId_(productId),
      quantity_(quantity),
      receivedOn_(receivedOn),
      expiry_(expiry) {}

void ReceiveCommand::execute() {
    addedBatch_ = inventory_.receive(productId_, quantity_, receivedOn_, expiry_);
}

void ReceiveCommand::undo() {
    if (!addedBatch_) {
        throw std::logic_error("Cannot undo a receive that was never executed");
    }
    inventory_.removeBatch(productId_, *addedBatch_);
    addedBatch_.reset();
}

std::string ReceiveCommand::description() const {
    return "Receive " + std::to_string(quantity_) + " x " + inventory_.product(productId_).name();
}

// ----- ShipCommand -----

ShipCommand::ShipCommand(Inventory& inventory, int productId, int quantity)
    : inventory_(inventory), productId_(productId), quantity_(quantity) {}

void ShipCommand::execute() {
    taken_ = inventory_.ship(productId_, quantity_);
}

void ShipCommand::undo() {
    if (taken_.empty()) {
        throw std::logic_error("Cannot undo a shipment that was never executed");
    }
    inventory_.restoreBatches(productId_, taken_);
    taken_.clear();
}

std::string ShipCommand::description() const {
    return "Ship " + std::to_string(quantity_) + " x " + inventory_.product(productId_).name();
}

// ----- CommandHistory -----

void CommandHistory::run(std::unique_ptr<Command> command) {
    if (!command) {
        throw std::invalid_argument("Command must not be empty");
    }
    command->execute();  // if this throws, the command is not stored
    done_.push_back(std::move(command));
}

std::string CommandHistory::undo() {
    if (done_.empty()) {
        throw std::logic_error("Nothing to undo");
    }
    std::unique_ptr<Command> last = std::move(done_.back());
    done_.pop_back();
    last->undo();
    return last->description();
}
