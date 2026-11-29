class Vehicle {
    protected int wheels;
    protected String name;

    Vehicle(String name, int wheels) {
        this.name = name;
        this.wheels = wheels;
    }

    String describe() {
        return name + " on " + wheels + " wheels";
    }

    int cost() {
        return wheels * 100;
    }
}

class Car extends Vehicle {
    protected int doors;

    Car(String name, int doors) {
        super(name, 4);
        this.doors = doors;
    }

    @Override
    String describe() {
        return super.describe() + ", " + doors + " doors";
    }

    @Override
    int cost() {
        return super.cost() + doors * 50;
    }
}

class SportsCar extends Car {
    private boolean turbo;

    SportsCar(String name, boolean turbo) {
        super(name, 2);
        this.turbo = turbo;
    }

    @Override
    String describe() {
        return super.describe() + (turbo ? ", turbo" : "");
    }

    @Override
    int cost() {
        return super.cost() * 2 + (turbo ? 1000 : 0);
    }
}

public class Prog {
    static String quote(Vehicle v) {
        return v.describe() + ": " + v.cost();
    }

    public static void run() {
        System.out.println(quote(new Vehicle("cart", 2)));
        System.out.println(quote(new Car("sedan", 4)));
        System.out.println(quote(new SportsCar("roadster", true)));
        System.out.println(quote(new SportsCar("coupe", false)));
    }
}
