#pragma once
#include <iostream>
using namespace std;
#include "singleton.h"
#include "factory.h"

class Command {
public:
    virtual void execute() = 0;
    virtual ~Command() = default;
};

class ProduceCommand : public Command {
    Factory* factory;
public:
    ProduceCommand(Factory* f) {
        factory = f;
    }
    void execute() override { factory->produce(); }
};

class ExportCommand : public Command {
    Inventory* inventory;
    string product;
public:
    ExportCommand(Inventory* i, string p) {
        inventory = i;
        product = p;
    }
    void execute() override { inventory->exportStock(product); }
};

class RestockCommand : public Command {
    Inventory* inventory;
public:
    RestockCommand(Inventory* i) {
        inventory = i;
    }
    void execute() override { inventory->restock(); }
};

class SwitchExportCommand : public Command {
    Inventory* inventory;
    ExportingBehavior* behav;
public:
    SwitchExportCommand(Inventory* i, ExportingBehavior* b) {
        inventory = i;
        behav = b;
    }
    void execute() override { inventory->setExportingBehavior(behav); }
};

class UseFactoryCommand : public Command {
    FactoryController* controller;
public:
    UseFactoryCommand(FactoryController* c) {
        controller = c;
    }
    void execute() override { controller->performProduce(); }
};

class SwitchFactoryCommand : public Command {
    FactoryController* controller;
    FactoryBehavior* factory;
public:
    SwitchFactoryCommand(FactoryController* c, FactoryBehavior* f) {
        controller = c;
        factory = f;
    }
    void execute() override { controller->setFactoryBehavior(factory); }
};

class RemoteControl {
    Command* slot;
public:
    RemoteControl() { slot = nullptr; }
    void setCommand(Command* command){
        slot=command;
    }
    void buttonWasPressed(){
        if(slot){slot->execute();}
    }
};