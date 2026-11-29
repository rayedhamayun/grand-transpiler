class Animal {
    String name;

    Animal(String name) {
        this.name = name;
    }

    String sound() {
        return "...";
    }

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

    String fetch() {
        return "fetched";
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

    String purr() {
        return "purr";
    }
}

public class Prog {
    public static String introduce(Animal animal) {
        return "meet: " + animal.describe();
    }

    public static void run() {
        System.out.println(new Cat().describe());
    }
}
