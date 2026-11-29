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

public class Prog {
    static String intro(Object a) {
        Animal animal = (Animal) a;
        String line = animal.describe() + " (" + animal.name.length() + " letters)";
        if (a instanceof Dog) {
            line = line + ", " + ((Dog) a).fetch();
        }
        if (a instanceof Cat) {
            line = line + ", " + ((Cat) a).lives + " lives";
        }
        return line;
    }

    public static void run() {
        System.out.println(intro(new Dog("rex")));
        System.out.println(intro(new Cat("whiskers")));
        Object pet = new Dog("fido");
        ((Dog) pet).name = ((Dog) pet).name + "!";
        System.out.println(intro(pet));
    }
}
