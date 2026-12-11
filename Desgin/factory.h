#pragma once
#include <iostream>
using namespace std;
#include "singleton.h"
#include "strategy.h"

class Product{
protected:
    string name;
    int woodpercent, price;

public:
    void gather(){ cout<<"Gathering "<<woodpercent<<"\% of wood\n"; }
    virtual void assemble()=0;
    void package(){ cout<<"Packaging the "<<name<<endl; }

    string getName(){ return name; }
    int getWood(){ return woodpercent; }
    int getPrice(){ return price; }
    virtual ~Product(){}
};

class Factory:public FactoryBehavior {
protected:
    string type;
    virtual Product* createProduct()=0;
public:
    void produce() override{
    Inventory* inventory = Inventory::getInstance();
    Product* product = createProduct();
    if(!inventory->useWood(product->getWood())){
        cout<<"Not enough wood to make a "<<product->getName()<<". Restock first.\n";
    }
    else{
        product->gather();
        product->assemble();
        product->package();
        inventory->storeProduct(product->getName(), product->getPrice());
    }
    delete product;
}
    string getType(){return type;}
};

class Broom:public Product{
public:
    Broom(){ name="Broom"; woodpercent=10; price=20;}
    void assemble() override{ cout<<"idk it's just a stick...\n"; }
};

class Chair:public Product{
public:
    Chair(){ name="Chair"; woodpercent=20; price=40;}
    void assemble() override{ cout<<"Adding legs...\n"; }
};

class Table:public Product{
public:
    Table(){ name="Table"; woodpercent=30; price=60;}
    void assemble() override{ cout<<"Polishing surface...\n"; }
};

class Wardrobe:public Product{
public:
    Wardrobe(){ name="Wardrobe"; woodpercent=40; price=120; }
    void assemble() override{ cout<<"Sanding doors...\n"; }
};

class BroomFactory:public Factory{
protected:
    Product* createProduct() override{ return new Broom(); }
public:
    void display() override{cout<<"This is a Broom Factory\n";}
    BroomFactory(){ type="Broom"; }
};

class ChairFactory:public Factory{
protected:
    Product* createProduct() override{ return new Chair(); }
public:
    void display() override{cout<<"This is a Chair Factory\n";}
    ChairFactory(){ type="Chair"; }
};

class TableFactory:public Factory{
protected:
    Product* createProduct() override{ return new Table(); }
public:
    void display() override{cout<<"This is a Table Factory\n";}
    TableFactory(){ type="Table"; }
};

class WardrobeFactory:public Factory{
protected:
    Product* createProduct() override{ return new Wardrobe(); }
public:
    void display() override{cout<<"This is a Wardrobe Factory\n";}
    WardrobeFactory(){ type="Wardrobe"; }
};