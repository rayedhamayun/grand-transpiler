class Robot {
    String charge() {
        return "charged";
    }

    String name() {
        return "robot";
    }
}

class Parrot {
    String name() {
        return "parrot";
    }
}

public class Prog {
    static String service(Object thing) {
        if (thing instanceof Robot) {
            return ((Robot) thing).name() + " " + ((Robot) thing).charge();
        }
        return ((Parrot) thing).name() + " fed";
    }

    public static void run() {
        System.out.println(service(new Robot()));
        System.out.println(service(new Parrot()));
    }
}
