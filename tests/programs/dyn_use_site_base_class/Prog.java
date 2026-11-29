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
    public static String introduce(Animal animal) {
        return "this is " + animal.describe();
    }

    public static void run() {
        System.out.println(new Dog().describe());
    }
}
