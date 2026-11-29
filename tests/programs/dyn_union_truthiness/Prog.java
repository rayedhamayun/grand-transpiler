public class Prog {
    static String present(int value) {
        return value != 0 ? "present" : "empty";
    }

    static String present(String value) {
        return !value.equals("") ? "present" : "empty";
    }

    public static void run() {
        System.out.println(present(0));
        System.out.println(present(9));
        System.out.println(present(""));
        System.out.println(present("hi"));
    }
}
