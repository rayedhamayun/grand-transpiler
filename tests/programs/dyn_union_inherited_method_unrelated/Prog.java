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

class Robot {
    String describe() {
        return "beep";
    }
}

public class Prog {
    static String talk(Object v) {
        if (v instanceof Robot) {
            return ((Robot) v).describe();
        }
        return ((Animal) v).describe();
    }

    public static void run() {
        Object v = new Dog("rex");
        System.out.println(talk(v));
        v = new Robot();
        System.out.println(talk(v));
        v = new Cat("kit");
        System.out.println(talk(v));
    }
}
