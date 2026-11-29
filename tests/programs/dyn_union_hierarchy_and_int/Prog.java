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
    static String react(Object v) {
        if (v instanceof Dog) {
            return ((Dog) v).describe() + " and " + ((Dog) v).fetch();
        }
        if (v instanceof Animal) {
            return ((Animal) v).describe();
        }
        return "number " + v;
    }

    public static void run() {
        System.out.println(react(new Dog()));
        System.out.println(react(new Cat()));
        System.out.println(react(7));
    }
}
