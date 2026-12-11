#pragma once
#include <iostream>
using namespace std;

class ExportingBehavior{
public:
    virtual int calc(int original)=0;
    virtual void display()=0;
    virtual ~ExportingBehavior(){}
};

class EgyptExp:public ExportingBehavior{
public:
    void display() override {cout<<"Exorting in Egypt\n";}
    int calc(int original) override {return original;};
};

class InternationalExp:public ExportingBehavior{
public:
    void display() override {cout<<"Exporting Internationally\n";}
    int calc(int original) override {return original*3;};
};

class FactoryBehavior{
public:
    virtual ~FactoryBehavior(){}
    virtual void display()=0;
    virtual void produce()=0;

};

class FactoryController{
    FactoryBehavior* currentFactory;
public:
    FactoryController(){ currentFactory = nullptr; }

    void setFactoryBehavior(FactoryBehavior* factory){
        currentFactory = factory;
        currentFactory->display();
    }
    void performProduce(){
        if(currentFactory==nullptr){
            cout<<"No factory selected.\n";
            return;
        }
        currentFactory->produce();
    }
    void getFactory(){
        currentFactory->display();
    }
};