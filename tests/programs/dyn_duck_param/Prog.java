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
    static int meet(Object thing, String who) {
        if (thing instanceof Robot) {
            ((Robot) thing).greet(who);
            return ((Robot) thing).power * 10;
        }
        ((Parrot) thing).greet(who);
        return ((Parrot) thing).power * 10;
    }

    public static void run() {
        System.out.println(meet(new Robot(), "cy"));
        System.out.println(meet(new Parrot(), "di"));
    }
}
