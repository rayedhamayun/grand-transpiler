class Robot {
    int power = 3;

    String name() {
        return "robot";
    }

    void greet(String who) {
        System.out.println("beep " + who);
    }
}

class Parrot {
    int power = 1;

    String name() {
        return "parrot";
    }

    void greet(String who) {
        System.out.println("hello " + who);
    }
}

public class Prog {
    public static void run() {
        Object thing = new Robot();
        System.out.println((thing instanceof Robot ? ((Robot) thing).name() : ((Parrot) thing).name())
                + " " + (thing instanceof Robot ? ((Robot) thing).power : ((Parrot) thing).power));
        if (thing instanceof Robot) {
            ((Robot) thing).greet("ann");
        } else {
            ((Parrot) thing).greet("ann");
        }
        thing = new Parrot();
        System.out.println((thing instanceof Robot ? ((Robot) thing).name() : ((Parrot) thing).name())
                + " " + (thing instanceof Robot ? ((Robot) thing).power : ((Parrot) thing).power));
        if (thing instanceof Robot) {
            ((Robot) thing).greet("bob");
        } else {
            ((Parrot) thing).greet("bob");
        }
    }
}
