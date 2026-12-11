#pragma once
#include <iostream>
#include <map>
using namespace std;
#include "strategy.h"

class Inventory{
private:
    static Inventory* uniqueInstance;
    ExportingBehavior* exportingBehavior;
    int woodPercent, profit;
    map<string, int> stock;
    map<string, int>price;
    Inventory(){
        exportingBehavior = new EgyptExp();
        woodPercent = 100;
        profit = 0;
        stock["Broom"]=0;
        stock["Chair"]=0;
        stock["Table"]=0;
        stock["Wardrobe"]=0;
    }
public:
    static Inventory* getInstance(){
        if (uniqueInstance==nullptr){ uniqueInstance=new Inventory(); }
        return uniqueInstance;
    }

    void setExportingBehavior(ExportingBehavior* behav){
        delete exportingBehavior;
        exportingBehavior = behav;
        exportingBehavior->display();
    }

    void exportStock(string name){
        if(stock[name]==0){
            cout<<"There are no "<<name<<"s left in stock.\n";
        }
        else{
            for(int i = 0; i<stock[name] ;i++){
                profit += exportingBehavior->calc(price[name]);
            }
            stock[name]=0;
        }
    }

    void restock() {
        int missing = 100-woodPercent;
        if(missing==0){
            cout<<"You've already got wood.\n";
        }
        else{
            int cost = missing * 5;
            woodPercent=100;
            profit -= cost;
            cout<<"Restocked. You now have wood.\nYou lost "<<cost<<"$ in the process.\n";
        }
    }

    void showDetails(){
        cout<<"Profit: "<<profit<<"\nWood: "<<woodPercent<<endl;
        
    }

    bool useWood(int amount){
        if(woodPercent < amount) return false;
        woodPercent -= amount;
        return true;
    }

    void storeProduct(string name, int productPrice){
        stock[name]++;
        price[name] = productPrice;
        cout<<"1 "<<name<<" stored in inventory.\n";
    }
    };

Inventory* Inventory::uniqueInstance = nullptr;