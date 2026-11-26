public class Prog {
    static String show(String value) {
        return "[" + value + "]";
    }

    public static void run() {
        int number = 41;
        System.out.println(show("" + number));
        number = number + 1;
        System.out.println(number);
        String text = "forty";
        System.out.println(show(text));
        text = text + 1;
        System.out.println(text);
        if (text.equals("forty1")) {
            System.out.println("text now");
        }

        String flag = "set";
        if (!flag.equals("")) {
            System.out.println("truthy " + flag);
        }
    }
}
