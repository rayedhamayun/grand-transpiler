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

class Robot {
    String label = "unit";

    String describe() {
        return "robot beeps";
    }
}

public class Prog {
    static String speak(Object v) {
        if (v instanceof Animal) {
            return ((Animal) v).describe();
        }
        return ((Robot) v).describe();
    }

    public static void run() {
        System.out.println(speak(new Dog()));
        System.out.println(speak(new Cat()));
        System.out.println(speak(new Robot()));
    }
}
