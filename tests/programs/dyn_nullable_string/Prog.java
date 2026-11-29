public class Prog {
    static Object nickname = null;

    static String greeting() {
        return nickname == null ? "hello stranger" : "hello " + nickname;
    }

    public static void run() {
        System.out.println(greeting());
        nickname = "sam";
        System.out.println(greeting());
    }
}
