public class Prog {
    static String nickname = "";

    static String greeting() {
        return nickname.equals("") ? "hello stranger" : "hello " + nickname;
    }

    public static void run() {
        System.out.println(greeting());
        nickname = "sam";
        System.out.println(greeting());
    }
}
