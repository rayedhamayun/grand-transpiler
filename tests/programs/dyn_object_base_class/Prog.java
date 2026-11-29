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
    Dog() {
        super("dog");
    }

    @Override
    String sound() {
        return "woof";
    }
}

class Cat extends Animal {
    Cat() {
        super("cat");
    }

    @Override
    String sound() {
        return "meow";
    }
}

public class Prog {
    public static void run() {
        Animal pet = new Dog();
        System.out.println(pet.describe());
        pet = new Cat();
        System.out.println(pet.describe());
        System.out.println(pet.name);
    }
}
