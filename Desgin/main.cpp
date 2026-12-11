#include <vector>
#include "command.h"

int main(){
    Inventory* inventory = Inventory::getInstance();
    RemoteControl remote;
    FactoryController controller;
    string products[] = {"Broom", "Chair", "Table", "Wardrobe"};

    vector<Factory*> factories;
    factories.push_back(new BroomFactory());
    factories.push_back(new ChairFactory());
    factories.push_back(new TableFactory());
    factories.push_back(new WardrobeFactory());
    controller.setFactoryBehavior(factories[0]);

    int choice, n;
    while(true){
        cout<<"\n1) Show  2) Produce  3) Switch factory  4) Export  5) Restock\n"
              "6) Switch market  0) Exit\n> ";
        cin>>choice;
        if(choice==0) break;

        Command* cmd = nullptr;
        if(choice==1){
            inventory->showDetails();
        }
        else if(choice==2){
            cmd = new UseFactoryCommand(&controller);
        }
        else if(choice==3){
            for(int i=0; i<(int)factories.size(); i++) cout<<i+1<<") "<<factories[i]->getType()<<"\n";
            cin>>n;
            cmd = new SwitchFactoryCommand(&controller, factories[n-1]);
        }
        else if(choice==4){
            cout<<"1) Broom  2) Chair  3) Table  4) Wardrobe\n";
            cin>>n;
            cmd = new ExportCommand(inventory, products[n-1]);
        }
        else if(choice==5){
            cmd = new RestockCommand(inventory);
        }
        else if(choice==6){
            cout<<"1) Egypt  2) International\n";
            cin>>n;
            if(n==1) cmd = new SwitchExportCommand(inventory, new EgyptExp());
            else cmd = new SwitchExportCommand(inventory, new InternationalExp());
        }

        if(cmd){
            remote.setCommand(cmd);
            remote.buttonWasPressed();
            delete cmd;
        }
    }

    for(Factory* f : factories) delete f;
    return 0;
}