abstract class Animal {
    String name;

    Animal(String name) {
        this.name = name;
    }

    abstract String sound();

    String describe() {
        return name + " says " + sound();
    }
}

class Dog extends Animal {
    Dog(String name) {
        super(name);
    }

    @Override
    String sound() {
        return "woof";
    }

    String fetch() {
        return name + " fetches";
    }
}

class Cat extends Animal {
    int lives = 9;

    Cat(String name) {
        super(name);
    }

    @Override
    String sound() {
        return "meow";
    }
}

abstract class Vehicle {
    abstract int wheels();
}

class Car extends Vehicle {
    @Override
    int wheels() {
        return 4;
    }
}

class Bike extends Vehicle {
    @Override
    int wheels() {
        return 2;
    }
}

public class Prog {
    static String describe(Object v) {
        if (v instanceof Animal) {
            return ((Animal) v).describe();
        }
        if (v instanceof Vehicle) {
            return "vehicle with " + ((Vehicle) v).wheels() + " wheels";
        }
        return "count " + ((Integer) v + 1);
    }

    public static void run() {
        Object v = new Dog("rex");
        System.out.println(describe(v));
        v = new Car();
        System.out.println(describe(v));
        v = 41;
        System.out.println(describe(v));
        v = new Cat("tom");
        System.out.println(describe(v));
        v = new Bike();
        System.out.println(describe(v));
    }
}
